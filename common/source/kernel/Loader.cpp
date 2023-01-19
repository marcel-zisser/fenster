#include "Loader.h"
#include "kprintf.h"
#include "ArchThreads.h"
#include "PageManager.h"
#include "ArchMemory.h"
#include "kstring.h"
#include "ArchInterrupts.h"
#include "Syscall.h"
#include "VfsSyscall.h"
#include <uvector.h>
#include "backtrace.h"
#include "Stabs2DebugInfo.h"
#include "SWEBDebugInfo.h"
#include <umemory.h>
#include "File.h"
#include "FileDescriptor.h"
#include "UserThread.h"
#include "UserProcess.h"

Loader::Loader(ssize_t fd) :
  brk_addr_lock_("Loader::brk_addr_lock_"),
  fd_(fd),
  hdr_(nullptr),
  phdrs_(),
  program_binary_lock_("Loader::program_binary_lock_"),
  userspace_debug_info_(nullptr){

  heap_start = HEAP_START;
  heap_start += PAGE_SIZE * (RandomGenerator::getInstance()->get64BitRandomNumber() % 1000);
  brk_addr_ = heap_start;

  shm_start_ = SHARED_MEMORY_START;
  shm_start_ += PAGE_SIZE * (RandomGenerator::getInstance()->get64BitRandomNumber() % 1000);
  shm_addr_ = shm_start_;
}

Loader::Loader(Loader &parent_loader, ssize_t fd) :
  arch_memory_(parent_loader.arch_memory_),
  brk_addr_(parent_loader.brk_addr_),
  heap_start(parent_loader.heap_start),
  brk_addr_lock_(parent_loader.brk_addr_lock_.getName()),
  shm_addr_(parent_loader.shm_addr_),
  shm_start_(parent_loader.shm_start_),
  fd_(fd),
  hdr_(nullptr),
  phdrs_(),
  program_binary_lock_(parent_loader.program_binary_lock_.getName()),
  userspace_debug_info_(nullptr) {}

Loader::~Loader()
{
  delete userspace_debug_info_;
  delete hdr_;
  userspace_debug_info_ = nullptr;
  hdr_ = nullptr;
}

Loader* Loader::createLoader(ssize_t fd)
{
  if (fd < 0) {
    return nullptr;
  }

  Loader* loader = new Loader(fd);

  if (!loader->loadExecutableAndInitProcess()) {
    delete loader;
    VfsSyscall::close(fd);
    return nullptr;
  }

  return loader;
}

Loader* Loader::copyLoader(Loader *parent_loader, ssize_t fd)
{
  auto* loader = new Loader(*parent_loader, fd);

  if (!loader->loadExecutableAndInitProcess()) {
    delete loader;
    return nullptr;
  }

  return loader;
}

void Loader::loadPage(pointer virtual_address, bool writing)
{
  pointer local_virt_addr = virtual_address;
  const pointer virt_page_start_addr = virtual_address & ~(PAGE_SIZE - 1);
  const pointer virt_page_end_addr = virt_page_start_addr + PAGE_SIZE;
  debug(LOADER, "Loader:loadPage: Request to load the page %ld for address %p.\n", (virt_page_start_addr / PAGE_SIZE), (void*)virtual_address);
  bool found_page_content = false;
  // get a new page for the mapping
//  size_t ppn = PageManager::instance()->allocPPN();
//  debug(LOADER, "alloced %ld\n", ppn);

  PagePreallocator preallocator(1);
  program_binary_lock_.acquire();

  // Iterate through all sections and load the ones intersecting into the page.
  for(ustl::list<Elf::Phdr>::iterator it = phdrs_.begin(); it != phdrs_.end(); it++)
  {
    if((*it).p_vaddr < virt_page_end_addr)
    {
      if((*it).p_vaddr + (*it).p_filesz > virt_page_start_addr)
      {
        const pointer  virt_start_addr = ustl::max(virt_page_start_addr, (*it).p_vaddr);
        const size_t   virt_offs_on_page = virt_start_addr - virt_page_start_addr;
        const l_off_t  bin_start_addr = (*it).p_offset + (virt_start_addr - (*it).p_vaddr);
        const size_t   bytes_to_load = ustl::min(virt_page_end_addr, (*it).p_vaddr + (*it).p_filesz) - virt_start_addr;
        //debug(LOADER, "Loader::loadPage: Loading %d bytes from binary address %p to virtual address %p\n",
        //      bytes_to_load, bin_start_addr, virt_start_addr);
        if(readFromBinary((char *)ArchMemory::getIdentAddressOfPPN(preallocator.peekLastPage()) + virt_offs_on_page, bin_start_addr, bytes_to_load))
        {
          program_binary_lock_.release();
          debug(LOADER, "ERROR! Some parts of the content could not be loaded from the binary.\n");
          preallocator.freeAllPages();
          Syscall::exit(999);
        }
        found_page_content = true;
      }
      else if((*it).p_vaddr + (*it).p_memsz > virt_page_start_addr)
      {
        found_page_content = true;
      }
    }
  }
  program_binary_lock_.release();

  preallocator.addPages(3);
  brk_addr_lock_.acquire();
  ((UserThread*)currentThread)->getUserProcess()->getThreadMapLock().acquire();
  UserProcess *currentProcess = ((UserThread*)currentThread)->getUserProcess();
  bool valid_heap_addr = heap_start <= virtual_address && virtual_address < HEAP_END && virtual_address < this->brk_addr_;
  bool valid_shm_addr = shm_start_ <= virtual_address && virtual_address < SHARED_MEMORY_END;

  debug(LOADER, "heap: %d\t shm: %d\n", valid_heap_addr, valid_shm_addr);
  if(!valid_heap_addr && !valid_shm_addr){
    if(!valid_heap_addr){
      if (!found_page_content && !((UserThread *) currentThread)->getUserProcess()->isReservedVPN(virt_page_start_addr / PAGE_SIZE)) {
        debug(LOADER, "Loader::loadPage: ERROR! No section refers to the given address.\n");
        ((UserThread *) currentThread)->getUserProcess()->getThreadMapLock().release();
        preallocator.freeAllPages();
        brk_addr_lock_.release();
        Syscall::exit(666);
      }
    }
  }
  ((UserThread*)currentThread)->getUserProcess()->getThreadMapLock().release();

  if(valid_shm_addr){
    brk_addr_lock_.release();
    bool found_page = false;
    currentProcess->getMmapObjectsLock().acquire();
    debug(SHARED_MEM, "searching in %d objs\n", currentProcess->getMmapObjects().size());
    size_t vpn = virtual_address / PAGE_SIZE;
//    size_t found_ppn = -1;
    bool private_ = 0;
    bool shared_ = 0;
    bool writeable_ = 0;
    size_t shm_page_index_ = 0;
    MmapObject *mem_obj_found = nullptr;

    for(auto mem_obj : currentProcess->getMmapObjects()) {
      ScopeLock mem_obj_lock(mem_obj->getPageMapLock());
      debug(SHARED_MEM, "searching in %d pages\n", mem_obj->getPageMap().size());
      if(mem_obj->getPageMap().count(vpn) == 1){
        debug(SHARED_MEM, "none %ld\n", mem_obj->getProt() == 0);
        if((!(mem_obj->getProt() & MmapObject::PROT_WRITE) && writing) || mem_obj->getProt() == 0){
          mem_obj_lock.~ScopeLock();
          currentProcess->getMmapObjectsLock().release();
          preallocator.freeAllPages();
          debug(LOADER, "Loader::loadPage: ERROR! Shared memory section is not writeable.\n");
          Syscall::exit(666);
        }
        found_page = true;
        if(mem_obj->getPageMap().at(vpn) == (size_t)-1){
          debug(SHARED_MEM, "page map: not mapped\n");
          if(mem_obj->getShmObj() != nullptr){
            debug(SHARED_MEM, "shm obj exists\n");
            size_t shared_ppns_index = vpn - mem_obj->getStartAddress() / PAGE_SIZE + mem_obj->getOffset() / PAGE_SIZE;
            shm_page_index_ = shared_ppns_index;
            debug(SHARED_MEM, "index: %ld\n", shared_ppns_index);
            ScopeLock shm_lock(mem_obj->getShmObj()->getSharedPPNsLock());
            if(mem_obj->getShmObj()->getSharedPPNs().at(shared_ppns_index).ppn_ == (size_t)-1){
              if(mem_obj->getFlags() & MmapObject::MAP_SHARED){
                debug(LOADER, "mapping i %ld -> %ld -> %ld\n", vpn - mem_obj->getStartAddress() / PAGE_SIZE, vpn, preallocator.peekLastPage());
                mem_obj->getShmObj()->getSharedPPNs().at(shared_ppns_index).ppn_ = preallocator.peekLastPage();
              }
              mem_obj->getPageMap().at(vpn) = preallocator.peekLastPage();
            } else {
              PageManager::instance()->freePPN(preallocator.popLastPage());
              preallocator.pushBack(mem_obj->getShmObj()->getSharedPPNs().at(shared_ppns_index).ppn_);
              debug(SHARED_MEM, "found existing ppn in shm_obj %d\n", preallocator.peekLastPage());
            }
          } else {
            debug(SHARED_MEM, "shm obj not exists\n");
            mem_obj->getPageMap().at(vpn) = preallocator.peekLastPage();
          }
        } else {
          debug(SHARED_MEM, "found existing ppn in mmap obj %d -> free %d\n", mem_obj->getPageMap().at(vpn), preallocator.peekLastPage());
          assert(preallocator.peekLastPage() != (size_t)-1 && "ppn shouldn't be -1 here");
          if(mem_obj->getFlags() & MmapObject::MAP_SHARED){
            PageManager::instance()->freePPN(preallocator.popLastPage());
            preallocator.pushBack(mem_obj->getPageMap().at(vpn));
          } else if(mem_obj->getFlags() & MmapObject::MAP_PRIVATE){
            size_t new_ppn = preallocator.peekLastPage();
            size_t old_ppn = mem_obj->getPageMap().at(vpn);

            auto *new_page = (uint64_t *)this->arch_memory_.getIdentAddressOfPPN(new_ppn);
            auto *old_page = (uint64_t *)this->arch_memory_.getIdentAddressOfPPN(old_ppn);
            memcpy(new_page, old_page, PAGE_SIZE);
          }
        }
//        found_ppn = preallocator.peekLastPage();
        mem_obj_found = mem_obj;
        private_ = mem_obj->getFlags() & MmapObject::MAP_PRIVATE;
        shared_ = mem_obj->getFlags() & MmapObject::MAP_SHARED;
        writeable_ = mem_obj->getProt() & MmapObject::PROT_WRITE;
        break;
      } else {
        debug(SHARED_MEM, "didn't find vpn %ld\n", vpn);
      }
    }
    currentProcess->getMmapObjectsLock().release();

    if(found_page){
       debug(LOADER, "mapping %ld -> %ld\n", vpn, preallocator.peekLastPage());

        SwappingThread::instance()->getIPTLock().acquire();
        SwappingThread::instance()->getSwapDeviceMapLock().acquire();
        arch_memory_.getArchMemoryLock().acquire();
        bool page_mapped = arch_memory_.mapPage(vpn, &preallocator, true, mem_obj_found->getShmObj(), shm_page_index_);
        arch_memory_.getArchMemoryLock().release();
        SwappingThread::instance()->getSwapDeviceMapLock().release();
        SwappingThread::instance()->getIPTLock().release();

        if (!page_mapped)
        {
          debug(LOADER, "Loader::loadPage: The page has been mapped by someone else.\n");
        } else {
          currentProcess->getThreadMapLock().acquire();
          if (currentProcess->isReservedVPN(vpn))
          {
            ((UserThread*)currentThread)->getVirtualPagesList().push_back(vpn);
          }
          currentProcess->getThreadMapLock().release();
        }      
        if(mem_obj_found->getFileObj() != nullptr){
          // TODO: watch offset and if mapping second page
          void* buffer = (void*)(vpn * PAGE_SIZE);
          size_t read_size = PAGE_SIZE;
          size_t remaining_bytes = mem_obj_found->getRealLength() % 4096;
          if(remaining_bytes != 0 && mem_obj_found->getEndAddress() - (size_t)buffer == PAGE_SIZE){
            read_size = remaining_bytes;
          }
          debug(SHARED_MEM, "readsize: %ld %ld %d\n", read_size, mem_obj_found->getRealLength(), mem_obj_found->getFileObj()->getFile()->getSize());
          mem_obj_found->getFileObj()->getFile()->read((char*)buffer, read_size, mem_obj_found->getOffset());
        }

        debug(LOADER, "Loader::loadPage: Load request for address %p has been successfully finished.\n", (void*)virtual_address);
        ArchMemoryMapping m = currentProcess->getLoader()->arch_memory_.resolveMapping(vpn);
        if(shared_)
          m.pt[m.pti].shared = 1;
        else if(private_)
          m.pt[m.pti].map_private = 1;

        m.pt[m.pti].writeable = writeable_;
        return;
    } else {
      debug(LOADER, "Loader::loadPage: ERROR! No shared memory section refers to the given address.\n");
      preallocator.freeAllPages();
      Syscall::exit(666);
    }
  }

  //TODO: rebuild map page so locks can be held (malloc RC -> brk can be decreased)
  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  arch_memory_.getArchMemoryLock().acquire();
  bool page_mapped = arch_memory_.mapPage(virt_page_start_addr / PAGE_SIZE, &preallocator, true);
  arch_memory_.getArchMemoryLock().release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();
  brk_addr_lock_.release();

  if (!page_mapped)
  {
    debug(LOADER, "Loader::loadPage: The page has been mapped by someone else.\n");
  } else {
    ((UserThread*)currentThread)->getUserProcess()->getThreadMapLock().acquire();
    if (((UserThread*)currentThread)->getUserProcess()->isReservedVPN(virt_page_start_addr / PAGE_SIZE))
    {
      ((UserThread*)currentThread)->getVirtualPagesList().push_back(virt_page_start_addr / PAGE_SIZE);
    }
    ((UserThread*)currentThread)->getUserProcess()->getThreadMapLock().release();
  }

  debug(LOADER, "Loader::loadPage: Load request for address %p has been successfully finished.\n", (void*)virtual_address);
  assert(local_virt_addr == virtual_address);
}

bool Loader::readFromBinary (char* buffer, l_off_t position, size_t length)
{
  assert(program_binary_lock_.isHeldBy(currentThread));
  VfsSyscall::lseek(fd_, position, SEEK_SET);
  return VfsSyscall::read(fd_, buffer, length) - (ssize_t)length;
}

bool Loader::readHeaders()
{
  ScopeLock lock(program_binary_lock_);
  hdr_ = new Elf::Ehdr;

  if(readFromBinary((char*)hdr_, 0, sizeof(Elf::Ehdr)))
  {
    debug(LOADER, "Loader::readHeaders: ERROR! The headers could not be load.\n");
    return false;
  }

  //checking elf-magic-numbers, format (32/64bit) and a few more things
  if (!Elf::headerCorrect(hdr_))
  {
    debug(LOADER, "Loader::readHeaders: ERROR! The headers are invalid.\n");
    return false;
  }

  if(sizeof(Elf::Phdr) != hdr_->e_phentsize)
  {
    debug(LOADER, "Expected program header size does not match advertised program header size\n");
    return false;
  }
  phdrs_.resize(hdr_->e_phnum);
  if(readFromBinary(reinterpret_cast<char*>(&phdrs_[0]), hdr_->e_phoff, hdr_->e_phnum*sizeof(Elf::Phdr)))
  {
    return false;
  }
  if(!prepareHeaders())
  {
    debug(LOADER, "Loader::readHeaders: ERROR! There are no valid sections in the binary.\n");
    return false;
  }
  return true;
}

void* Loader::getEntryFunction() const
{
  return (void*)hdr_->e_entry;
}

bool Loader::loadExecutableAndInitProcess()
{
  debug ( LOADER,"Loader::loadExecutableAndInitProcess: going to load an executable\n" );

  if(!readHeaders())
    return false;

  debug ( LOADER,"loadExecutableAndInitProcess: Entry: %zx, num Sections %zx\n",hdr_->e_entry, (size_t)hdr_->e_phnum );
  if (LOADER & OUTPUT_ADVANCED)
    Elf::printElfHeader ( *hdr_ );

  if (USERTRACE & OUTPUT_ENABLED)
    loadDebugInfoIfAvailable();

  return true;
}

bool Loader::loadDebugInfoIfAvailable()
{
  assert(!userspace_debug_info_ && "You may not load User Debug Info twice!");

  debug(USERTRACE, "loadDebugInfoIfAvailable start\n");
  if (sizeof(Elf::Shdr) != hdr_->e_shentsize)
  {
    debug(USERTRACE, "Expected section header size does not match advertised section header size\n");
    return false;
  }

  ScopeLock lock(program_binary_lock_);

  ustl::vector<Elf::Shdr> section_headers;
  section_headers.resize(hdr_->e_shnum);
  if (readFromBinary(reinterpret_cast<char*>(&section_headers[0]), hdr_->e_shoff, hdr_->e_shnum*sizeof(Elf::Shdr)))
  {
    debug(USERTRACE, "Failed to load section headers!\n");
    return false;
  }

  // now that we have loaded the section headers, we want to find and load the section that contains
  // the section names
  // in the simple case this section name section is only 0xFF00 bytes long, in that case
  // loading is simple. we only support this case for now

  size_t section_name_section = hdr_->e_shstrndx;
  size_t section_name_size = section_headers[section_name_section].sh_size;
  ustl::vector<char> section_names(section_name_size);

  if (readFromBinary(&section_names[0], section_headers[section_name_section].sh_offset, section_name_size ))
  {
    debug(USERTRACE, "Failed to load section name section\n");
    return false;
  }

  // now that we have names we read through all the sections
  // and load the two we're interested in

  char *stab_data=0;
  char *stabstr_data=0;
  char* sweb_data=0;
  size_t stab_data_size=0;
  size_t sweb_data_size=0;

  for (Elf::Shdr const &section: section_headers)
  {
    if (section.sh_name)
    {
      if (!strcmp(&section_names[section.sh_name], ".stab"))
      {
        debug(USERTRACE, "Found stab section, index is %d\n", section.sh_name);
        if (stab_data)
        {
          debug(USERTRACE, "Already loaded the stab section?, skipping\n");
        }
        else
        {
          size_t size = section.sh_size;
          stab_data = new char[size];
          stab_data_size = size;
          if (readFromBinary(stab_data, section.sh_offset, size))
          {
            debug(USERTRACE, "Failed to load stab section!\n");
            delete[] stab_data;
            stab_data=0;
          }
        }
      }
      if (!strcmp(&section_names[section.sh_name], ".stabstr"))
      {
        debug(USERTRACE, "Found stabstr section, index is %d\n", section.sh_name);
        if (stabstr_data)
        {
          debug(USERTRACE, "Already loaded the stabstr section?, skipping\n");
        }
        else
        {
          size_t size = section.sh_size;
          stabstr_data = new char[size];
          if (readFromBinary(stabstr_data, section.sh_offset, size))
          {
            debug(USERTRACE, "Failed to load stabstr section!\n");
            delete[] stabstr_data;
            stabstr_data=0;
          }
        }
      }
      if (!strcmp(&section_names[section.sh_name], ".swebdbg")) {
        debug(USERTRACE, "Found SWEBDbg Infos\n");
        size_t size = section.sh_size;
        if(size) {
          sweb_data = new char[size];
          sweb_data_size = size;
          if (readFromBinary(sweb_data, section.sh_offset, size)) {
            debug(USERTRACE, "Could not read swebdbg section!\n");
            delete[] sweb_data;
            sweb_data = 0;
          }
        } else {
          debug(USERTRACE, "SWEBDbg Infos are empty\n");
          delete[] stab_data;
          delete[] stabstr_data;
          return false;
        }
      }
    }
  }

  if ((!stab_data || !stabstr_data) && !sweb_data)
  {
    delete[] stab_data;
    delete[] stabstr_data;
    debug(USERTRACE, "Failed to load necessary debug data!\n");
    return false;
  }

    if(stab_data) {
      userspace_debug_info_ = new Stabs2DebugInfo(stab_data, stab_data + stab_data_size, stabstr_data);
    } else {
      userspace_debug_info_ = new SWEBDebugInfo(sweb_data, sweb_data + sweb_data_size);
    }
  return true;
}

Stabs2DebugInfo const *Loader::getDebugInfos()const
{
  return userspace_debug_info_;
}

bool Loader::prepareHeaders()
{
  ustl::list<Elf::Phdr>::iterator it, it2;
  for(it = phdrs_.begin(); it != phdrs_.end(); it++)
  {
    // remove sections which shall not be load from anywhere
    if((*it).p_type != Elf::PT_LOAD || ((*it).p_memsz == 0 && (*it).p_filesz == 0))
    {
      it = phdrs_.erase(it, 1) - 1;
      continue;
    }
    // check if some sections shall load data from the binary to the same location
    for(it2 = phdrs_.begin(); it2 != it; it2++)
    {
      if(ustl::max((*it).p_vaddr, (*it2).p_vaddr) <
         ustl::min((*it).p_vaddr + (*it).p_filesz, (*it2).p_vaddr + (*it2).p_filesz))
      {
        debug(LOADER, "Loader::prepareHeaders: Failed to load the segments, some of them overlap!\n");
        return false;
      }
    }
  }
  return phdrs_.size() > 0;
}


