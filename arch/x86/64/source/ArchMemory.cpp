#include "ArchMemory.h"
#include "ArchInterrupts.h"
#include "kprintf.h"
#include "assert.h"
#include "PageManager.h"
#include "kstring.h"
#include "ArchThreads.h"
#include "Thread.h"
#include "UserThread.h"
#include "UserProcess.h"
#include "SwappingThread.h"
#include "VfsSyscall.h"
#include "SharedMemoryObject.h"


PageMapLevel4Entry kernel_page_map_level_4[PAGE_MAP_LEVEL_4_ENTRIES] __attribute__((aligned(0x1000)));
PageDirPointerTableEntry kernel_page_directory_pointer_table[2 * PAGE_DIR_POINTER_TABLE_ENTRIES] __attribute__((aligned(0x1000)));
PageDirEntry kernel_page_directory[2 * PAGE_DIR_ENTRIES] __attribute__((aligned(0x1000)));
PageTableEntry kernel_page_table[8 * PAGE_TABLE_ENTRIES] __attribute__((aligned(0x1000)));


ArchMemory::ArchMemory(): arch_memory_lock_("ArchMemory::arch_memory")
{
  assert(currentThread->holding_lock_list_ == nullptr && "Never hold locks in allocPPN!\n");
  page_map_level_4_ = PageManager::instance()->allocPPN();
  PageMapLevel4Entry* new_pml4 = (PageMapLevel4Entry*) getIdentAddressOfPPN(page_map_level_4_);
  memcpy((void*) new_pml4, (void*) kernel_page_map_level_4, PAGE_SIZE);
  memset(new_pml4, 0, PAGE_SIZE / 2); // should be zero, this is just for safety
}

ArchMemory::ArchMemory(ArchMemory &parent_arch_memory) : arch_memory_lock_("ArchMemory::arch_memory_lock_") {
  assert(currentThread->holding_lock_list_ == nullptr && "Never hold locks in allocPPN!\n");
  debug(SWAPPING_THREAD, "CCTor Parent: %p ArchMem %p\n", &parent_arch_memory ,this);
  // TODO TUTOR [SWAP] I recommend the PreAllocator object!
  page_map_level_4_ = PageManager::instance()->allocPPN();
  ustl::list<uint32> reservedPPNs;
  size_t number_of_required_ppns = 0;
  size_t number_of_required_ppns_check = 0;

  do{
    parent_arch_memory.arch_memory_lock_.acquire();
    number_of_required_ppns = findNumberOfRequiredPPNs(parent_arch_memory);
    parent_arch_memory.arch_memory_lock_.release();

    for(size_t i = 0; i < number_of_required_ppns; i++)
    {
      reservedPPNs.push_back(PageManager::instance()->allocPPN());
    }

    SwappingThread::instance()->getSwappingLock().acquire();
    SwappingThread::instance()->getIPTLock().acquire();
    SwappingThread::instance()->getSwapDeviceMapLock().acquire();
    parent_arch_memory.arch_memory_lock_.acquire();

    number_of_required_ppns_check = findNumberOfRequiredPPNs(parent_arch_memory);

    if (number_of_required_ppns >= number_of_required_ppns_check)
    {

      for (size_t i = 0; i < number_of_required_ppns - number_of_required_ppns_check; i++){
        PageManager::instance()->freePPN(reservedPPNs.front());
        reservedPPNs.pop_front();
      }

      number_of_required_ppns = number_of_required_ppns_check;
    } else {

      for(auto ppn : reservedPPNs)
        PageManager::instance()->freePPN(ppn);

      reservedPPNs.clear();

      parent_arch_memory.arch_memory_lock_.release();
      SwappingThread::instance()->getSwapDeviceMapLock().release();
      SwappingThread::instance()->getIPTLock().release();
      SwappingThread::instance()->getSwappingLock().release();
    }
  } while(number_of_required_ppns != number_of_required_ppns_check);


  auto *parent_pml4 = (PageMapLevel4Entry *) getIdentAddressOfPPN(parent_arch_memory.page_map_level_4_);
  auto *child_pml4 = (PageMapLevel4Entry *) getIdentAddressOfPPN(page_map_level_4_);
  memcpy(child_pml4, parent_pml4, PAGE_SIZE);

  for (uint64 pml4_counter = 0; pml4_counter < PAGE_MAP_LEVEL_4_ENTRIES / 2; pml4_counter++)
  {
    if (parent_pml4[pml4_counter].present == 1)
    {
      child_pml4[pml4_counter].page_ppn = uint64(reservedPPNs.front());
      reservedPPNs.pop_front();

      auto *parent_pdpt = (PageDirPointerTableEntry *) getIdentAddressOfPPN(parent_pml4[pml4_counter].page_ppn);
      auto *child_pdpt = (PageDirPointerTableEntry *) getIdentAddressOfPPN(child_pml4[pml4_counter].page_ppn);
      memcpy(child_pdpt, parent_pdpt, PAGE_SIZE);

      for (uint64 pdpt_counter = 0; pdpt_counter < PAGE_DIR_POINTER_TABLE_ENTRIES; pdpt_counter++)
      {
        if (parent_pdpt[pdpt_counter].pd.present == 1)
        {
          child_pdpt[pdpt_counter].pd.page_ppn = uint64(reservedPPNs.front());
          reservedPPNs.pop_front();

          auto *parent_pd = (PageDirEntry *) getIdentAddressOfPPN(parent_pdpt[pdpt_counter].pd.page_ppn);
          auto *child_pd = (PageDirEntry *) getIdentAddressOfPPN(child_pdpt[pdpt_counter].pd.page_ppn);
          memcpy(child_pd, parent_pd, PAGE_SIZE);

          for (uint64 pd_counter = 0; pd_counter < PAGE_DIR_ENTRIES; pd_counter++)
          {
            if (parent_pd[pd_counter].pt.present == 1)
            {
              child_pd[pd_counter].pt.page_ppn = uint64(reservedPPNs.front());
              reservedPPNs.pop_front();

              auto *parent_pt = (PageTableEntry *) getIdentAddressOfPPN(parent_pd[pd_counter].pt.page_ppn);
              auto *child_pt = (PageTableEntry *) getIdentAddressOfPPN(child_pd[pd_counter].pt.page_ppn);
              memcpy(child_pt, parent_pt, PAGE_SIZE);

              for (uint64 pt_counter = 0; pt_counter < PAGE_TABLE_ENTRIES; pt_counter++)
              {
                if (parent_pt[pt_counter].present == 1 || parent_pt[pt_counter].swapped == 1)
                {
                  parent_pt[pt_counter].cow = 1;
                  child_pt[pt_counter].cow = 1;

                  parent_pt[pt_counter].writeable = 0; // switch to non-writable to trigger a page fault
                  child_pt[pt_counter].writeable = 0;  // switch to non-writable to trigger a page fault

                  if (parent_pt[pt_counter].present == 1)
                  {
                    SwappingThread::instance()->insertIntoInvertedPageTable(parent_pt[pt_counter].page_ppn, this, pml4_counter, pdpt_counter, pd_counter, pt_counter);
                  }
                  else if(parent_pt[pt_counter].swapped == 1)
                  {
                    SwappingThread::instance()->insertIntoSwapDeviceMap(parent_pt[pt_counter].page_ppn, this, pml4_counter, pdpt_counter, pd_counter, pt_counter);
                  }
                }
              }
            }
          }
        }
      }
    }
  }

  parent_arch_memory.arch_memory_lock_.release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();
  SwappingThread::instance()->getSwappingLock().release();
}

size_t ArchMemory::findNumberOfRequiredPPNs(ArchMemory &a_mem) {
  size_t retVal = 0;

  auto *a_mem_pml4 = (PageMapLevel4Entry *) getIdentAddressOfPPN(a_mem.page_map_level_4_);
  for (uint64 pml4_counter = 0; pml4_counter < PAGE_MAP_LEVEL_4_ENTRIES / 2; pml4_counter++)
  {
    if (a_mem_pml4[pml4_counter].present == 1)
    {
      retVal++;

      auto *a_mem_pdpt = (PageDirPointerTableEntry *) getIdentAddressOfPPN(a_mem_pml4[pml4_counter].page_ppn);
      for (uint64 pdpt_counter = 0; pdpt_counter < PAGE_DIR_POINTER_TABLE_ENTRIES; pdpt_counter++)
      {
        if (a_mem_pdpt[pdpt_counter].pd.present == 1)
        {
          retVal++;

          auto *parent_pd = (PageDirEntry *) getIdentAddressOfPPN(a_mem_pdpt[pdpt_counter].pd.page_ppn);
          for (uint64 pd_counter = 0; pd_counter < PAGE_DIR_ENTRIES; pd_counter++)
          {
            if (parent_pd[pd_counter].pt.present == 1)
            {
              retVal++;
            }
          }
        }
      }
    }
  }
  return retVal;
}


template<typename T>
bool ArchMemory::checkAndRemove(pointer map_ptr, uint64 index)
{
  T* map = (T*) map_ptr;
  debug(A_MEMORY, "%s: page %p index %zx\n", __PRETTY_FUNCTION__, map, index);
  ((uint64*) map)[index] = 0;
  for (uint64 i = 0; i < PAGE_DIR_ENTRIES; i++)
  {
    if (map[i].present != 0)
      return false;
  }
  return true;
}

bool ArchMemory::checkAndRemovePT(pointer map_ptr, uint64 index)
{
  PageTableEntry * map = (PageTableEntry*) map_ptr;
  debug(A_MEMORY, "%s: page %p index %zx\n", __PRETTY_FUNCTION__, map, index);
  ((uint64*) map)[index] = 0;
  for (uint64 i = 0; i < PAGE_DIR_ENTRIES; i++)
  {
    if (map[i].present != 0 || map[i].swapped != 0)
      return false;
  }
  return true;
}

bool ArchMemory::unmapPage(uint64 virtual_page)
{
  //return true;
  assert(SwappingThread::instance()->getIPTLock().isHeldBy(currentThread) && "IPT should be locked by calling thread when unmapping a page!");
  assert(SwappingThread::instance()->getSwapDeviceMapLock().isHeldBy(currentThread) && "Swap Device Map should be locked by calling thread when unmapping a page!");
  assert(arch_memory_lock_.isHeldBy(currentThread) && "ArchMemory should be locked by calling thread when unmapping a page!");

  ArchMemoryMapping m = resolveMapping(virtual_page);
  assert(m.page_ppn != 0);
  assert(m.page_size == PAGE_SIZE);
  assert(m.pt[m.pti].present || m.pt[m.pti].swapped);
  m.pt[m.pti].present = 0;

  if(m.pt[m.pti].swapped == 0) {
    SwappingThread::instance()->removeFromInvertedPageTable(m.page_ppn, this);
    if(!(m.pt[m.pti].shared || m.pt[m.pti].map_private)){
      SwappingThread::instance()->eraseAndFreeFromIPT(m.page_ppn, false);
    } else {
      SwappingThread::instance()->eraseAndFreeFromIPT(m.page_ppn, true);
    }

  } else {
    m.pt[m.pti].swapped = 0;
    SwappingThread::instance()->removeFromSwapDeviceMap(m.page_ppn, this);
  }

  ((uint64*)m.pt)[m.pti] = 0; // for easier debugging

  bool empty = checkAndRemovePT(getIdentAddressOfPPN(m.pt_ppn), m.pti);
  if (empty)
  {
    empty = checkAndRemove<PageDirPageTableEntry>(getIdentAddressOfPPN(m.pd_ppn), m.pdi);
    PageManager::instance()->freePPN(m.pt_ppn);
  }
  if (empty)
  {
    empty = checkAndRemove<PageDirPointerTablePageDirEntry>(getIdentAddressOfPPN(m.pdpt_ppn), m.pdpti);
    PageManager::instance()->freePPN(m.pd_ppn);
  }
  if (empty)
  {
    empty = checkAndRemove<PageMapLevel4Entry>(getIdentAddressOfPPN(m.pml4_ppn), m.pml4i);
    PageManager::instance()->freePPN(m.pdpt_ppn);
  }

  return true;
}

template<typename T>
bool ArchMemory::insert(pointer map_ptr, uint64 index, uint64 ppn, uint64 bzero, uint64 size, uint64 user_access,
                        uint64 writeable)
{
  assert(map_ptr & ~0xFFFFF00000000000ULL);
  T* map = (T*) map_ptr;
  debug(A_MEMORY, "%s: page %p index %zx ppn_ %zx user_access %zx size %zx\n", __PRETTY_FUNCTION__, map, index, ppn,
        user_access, size);
  if (bzero)
  {
    memset((void*) getIdentAddressOfPPN(ppn), 0, PAGE_SIZE);
    assert(((uint64* )map)[index] == 0);
  }
  map[index].size = size;
  map[index].writeable = writeable;
  map[index].page_ppn = ppn;
  map[index].user_access = user_access;
  map[index].present = 1;
  return true;
}

bool ArchMemory::mapPage(uint64 virtual_page, uint64 physical_page, uint64 user_access, SharedMemoryObject* shm_obj __attribute__((unused)), size_t shm_index __attribute__((unused)))
{
  debug(A_MEMORY, "%zx %zx %zx %zx\n", page_map_level_4_, virtual_page, physical_page, user_access);
  // assert(currentThread->holding_lock_list_ == nullptr && "Never hold locks in mapPage!\n");

  uint32 pdpt_ppn = PageManager::instance()->allocPPN();
  uint32 pd_ppn = PageManager::instance()->allocPPN();
  uint32 pt_ppn = PageManager::instance()->allocPPN();

  // TODO TUTOR [SWAP] ScopeLocks + It might not even be possible to always acquire the lock here,
  //  consider stacks and the heap (you'll have to release locks guarding the conditions that you are trying to map pages on)
  SwappingThread::instance()->getSwappingLock().acquire();
  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  getArchMemoryLock().acquire();
  ArchMemoryMapping m = resolveMapping(page_map_level_4_, virtual_page);
  assert((m.page_size == 0) || (m.page_size == PAGE_SIZE));

  if (m.pdpt_ppn == 0)
  {
    m.pdpt_ppn = pdpt_ppn;
    insert<PageMapLevel4Entry>((pointer) m.pml4, m.pml4i, m.pdpt_ppn, 1, 0, 1, 1);
  } else {
    PageManager::instance()->freePPN(pdpt_ppn);
  }

  if (m.pd_ppn == 0)
  {
    m.pd_ppn = pd_ppn;
    insert<PageDirPointerTablePageDirEntry>(getIdentAddressOfPPN(m.pdpt_ppn), m.pdpti, m.pd_ppn, 1, 0, 1, 1);
  } else {
    PageManager::instance()->freePPN(pd_ppn);
  }

  if (m.pt_ppn == 0)
  {
    m.pt_ppn = pt_ppn;
    insert<PageDirPageTableEntry>(getIdentAddressOfPPN(m.pd_ppn), m.pdi, m.pt_ppn, 1, 0, 1, 1);
  } else {
    PageManager::instance()->freePPN(pt_ppn);
  }

  if (m.page_ppn == 0)
  {
    if(shm_obj == nullptr)
      SwappingThread::instance()->insertIntoInvertedPageTable(physical_page, this, m.pml4i, m.pdpti, m.pdi, m.pti);
   else
      SwappingThread::instance()->insertIntoInvertedPageTable(physical_page, this, m.pml4i, m.pdpti, m.pdi, m.pti, shm_obj, shm_index);
    auto inserted = insert<PageTableEntry>(getIdentAddressOfPPN(m.pt_ppn), m.pti, physical_page, 0, 0, user_access, 1);

    getArchMemoryLock().release();
    SwappingThread::instance()->getSwapDeviceMapLock().release();
    SwappingThread::instance()->getIPTLock().release();
    SwappingThread::instance()->getSwappingLock().release();

    return inserted;
  }

  getArchMemoryLock().release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();
  SwappingThread::instance()->getSwappingLock().release();
  return false;
}

bool ArchMemory::isPageMapped(uint64 virtual_page)
{
  ArchMemoryMapping m = resolveMapping(page_map_level_4_, virtual_page);
  assert((m.page_size == 0) || (m.page_size == PAGE_SIZE));

  if (m.page_ppn == 0)
  {
    return false;
  }

  return true;
}

ArchMemory::~ArchMemory()
{
  assert(SwappingThread::instance()->getIPTLock().isHeldBy(currentThread) && "IPT should be locked while ArchMem destructor!");
  assert(SwappingThread::instance()->getSwapDeviceMapLock().isHeldBy(currentThread) && "Swap Device Map should be locked while ArchMem destructor!");
  assert(currentThread->kernel_registers_->cr3 != page_map_level_4_ * PAGE_SIZE && "thread deletes its own arch memory");

  getArchMemoryLock().acquire();

  PageMapLevel4Entry* pml4 = (PageMapLevel4Entry*) getIdentAddressOfPPN(page_map_level_4_);
  for (uint64 pml4i = 0; pml4i < PAGE_MAP_LEVEL_4_ENTRIES / 2; pml4i++) // free only lower half
  {
    if (pml4[pml4i].present)
    {
      PageDirPointerTableEntry* pdpt = (PageDirPointerTableEntry*) getIdentAddressOfPPN(pml4[pml4i].page_ppn);
      for (uint64 pdpti = 0; pdpti < PAGE_DIR_POINTER_TABLE_ENTRIES; pdpti++)
      {
        if (pdpt[pdpti].pd.present)
        {
          assert(pdpt[pdpti].pd.size == 0);
          PageDirEntry* pd = (PageDirEntry*) getIdentAddressOfPPN(pdpt[pdpti].pd.page_ppn);
          for (uint64 pdi = 0; pdi < PAGE_DIR_ENTRIES; pdi++)
          {
            if (pd[pdi].pt.present)
            {
              assert(pd[pdi].pt.size == 0);
              PageTableEntry* pt = (PageTableEntry*) getIdentAddressOfPPN(pd[pdi].pt.page_ppn);
              for (uint64 pti = 0; pti < PAGE_TABLE_ENTRIES; pti++)
              {
                if (!pt[pti].present && !pt[pti].swapped)
                {
                  continue;
                }
                pt[pti].present = 0;

                if(pt[pti].swapped == 0) {
                  SwappingThread::instance()->removeFromInvertedPageTable(pt[pti].page_ppn, this);
                  if(!(pt[pti].shared || pt[pti].map_private)){
                    SwappingThread::instance()->eraseAndFreeFromIPT(pt[pti].page_ppn, false);
                  } else {
                    SwappingThread::instance()->eraseAndFreeFromIPT(pt[pti].page_ppn, true);
                  }

                } else {
                  pt[pti].swapped = 0;
                  SwappingThread::instance()->removeFromSwapDeviceMap(pt[pti].page_ppn, this);
                }
              }
              pd[pdi].pt.present = 0;
              PageManager::instance()->freePPN(pd[pdi].pt.page_ppn);
            }
          }
          pdpt[pdpti].pd.present = 0;
          PageManager::instance()->freePPN(pdpt[pdpti].pd.page_ppn);
        }
      }
      pml4[pml4i].present = 0;
      PageManager::instance()->freePPN(pml4[pml4i].page_ppn);
    }
  }
  PageManager::instance()->freePPN(page_map_level_4_);
  arch_memory_lock_.release();
}

pointer ArchMemory::checkAddressValid(uint64 vaddress_to_check)
{
  ArchMemoryMapping m = resolveMapping(page_map_level_4_, vaddress_to_check / PAGE_SIZE);
  if (m.page != 0)
  {
    debug(A_MEMORY, "checkAddressValid %zx and %zx -> true\n", page_map_level_4_, vaddress_to_check);
    return m.page | (vaddress_to_check % m.page_size);
  }
  else
  {
    debug(A_MEMORY, "checkAddressValid %zx and %zx -> false\n", page_map_level_4_, vaddress_to_check);
    return 0;
  }
}

const ArchMemoryMapping ArchMemory::resolveMapping(uint64 vpage)
{
  return resolveMapping(page_map_level_4_, vpage);
}

const ArchMemoryMapping ArchMemory::resolveMapping(uint64 pml4, uint64 vpage)
{
  ArchMemoryMapping m;

  m.pti = vpage;
  m.pdi = m.pti / PAGE_TABLE_ENTRIES;
  m.pdpti = m.pdi / PAGE_DIR_ENTRIES;
  m.pml4i = m.pdpti / PAGE_DIR_POINTER_TABLE_ENTRIES;

  m.pti %= PAGE_TABLE_ENTRIES;
  m.pdi %= PAGE_DIR_ENTRIES;
  m.pdpti %= PAGE_DIR_POINTER_TABLE_ENTRIES;
  m.pml4i %= PAGE_MAP_LEVEL_4_ENTRIES;

  assert(pml4 < PageManager::instance()->getTotalNumPages());
  m.pml4 = (PageMapLevel4Entry*) getIdentAddressOfPPN(pml4);
  m.pdpt = 0;
  m.pd = 0;
  m.pt = 0;
  m.page = 0;
  m.pml4_ppn = pml4;
  m.pdpt_ppn = 0;
  m.pd_ppn = 0;
  m.pt_ppn = 0;
  m.page_ppn = 0;
  m.page_size = 0;
  if (m.pml4[m.pml4i].present)
  {
    m.pdpt_ppn = m.pml4[m.pml4i].page_ppn;
    m.pdpt = (PageDirPointerTableEntry*) getIdentAddressOfPPN(m.pml4[m.pml4i].page_ppn);
    if (m.pdpt[m.pdpti].pd.present && !m.pdpt[m.pdpti].pd.size) // 1gb page ?
    {
      m.pd_ppn = m.pdpt[m.pdpti].pd.page_ppn;
      if (m.pd_ppn > PageManager::instance()->getTotalNumPages())
      {
        debug(A_MEMORY, "%zx\n", m.pd_ppn);
      }
      assert(m.pd_ppn < PageManager::instance()->getTotalNumPages());
      m.pd = (PageDirEntry*) getIdentAddressOfPPN(m.pdpt[m.pdpti].pd.page_ppn);
      if (m.pd[m.pdi].pt.present && !m.pd[m.pdi].pt.size) // 2mb page ?
      {
        m.pt_ppn = m.pd[m.pdi].pt.page_ppn;
        assert(m.pt_ppn < PageManager::instance()->getTotalNumPages());
        m.pt = (PageTableEntry*) getIdentAddressOfPPN(m.pd[m.pdi].pt.page_ppn);
        if (m.pt[m.pti].present || m.pt[m.pti].swapped)
        {
          if(m.pt[m.pti].present)
            m.page = getIdentAddressOfPPN(m.pt[m.pti].page_ppn);
          m.page_ppn = m.pt[m.pti].page_ppn;
          // assert(m.page_ppn < PageManager::instance()->getTotalNumPages());
          m.page_size = PAGE_SIZE;
        }
      }
      else if (m.pd[m.pdi].page.present)
      {
        m.page_size = PAGE_SIZE * PAGE_TABLE_ENTRIES;
        m.page_ppn = m.pd[m.pdi].page.page_ppn;
        m.page = getIdentAddressOfPPN(m.pd[m.pdi].page.page_ppn);
      }
    }
    else if (m.pdpt[m.pdpti].page.present)
    {
      m.page_size = PAGE_SIZE * PAGE_TABLE_ENTRIES * PAGE_DIR_ENTRIES;
      m.page_ppn = m.pdpt[m.pdpti].page.page_ppn;
      assert(m.page_ppn < PageManager::instance()->getTotalNumPages());
      m.page = getIdentAddressOfPPN(m.pdpt[m.pdpti].page.page_ppn);
    }
  }
  return m;
}

size_t ArchMemory::get_PPN_Of_VPN_In_KernelMapping(size_t virtual_page, size_t *physical_page,
                                                   size_t *physical_pte_page)
{
  ArchMemoryMapping m = resolveMapping(((uint64) VIRTUAL_TO_PHYSICAL_BOOT(kernel_page_map_level_4) / PAGE_SIZE),
                                       virtual_page);
  if (physical_page)
    *physical_page = m.page_ppn;
  if (physical_pte_page)
    *physical_pte_page = m.pt_ppn;
  return m.page_size;
}

void ArchMemory::mapKernelPage(size_t virtual_page, size_t physical_page)
{
  ArchMemoryMapping mapping = resolveMapping(((uint64) VIRTUAL_TO_PHYSICAL_BOOT(kernel_page_map_level_4) / PAGE_SIZE),
                                             virtual_page);
  PageMapLevel4Entry* pml4 = kernel_page_map_level_4;
  assert(pml4[mapping.pml4i].present);
  PageDirPointerTableEntry *pdpt = (PageDirPointerTableEntry*) getIdentAddressOfPPN(pml4[mapping.pml4i].page_ppn);
  assert(pdpt[mapping.pdpti].pd.present);
  PageDirEntry *pd = (PageDirEntry*) getIdentAddressOfPPN(pdpt[mapping.pdpti].pd.page_ppn);
  assert(pd[mapping.pdi].pt.present);
  PageTableEntry *pt = (PageTableEntry*) getIdentAddressOfPPN(pd[mapping.pdi].pt.page_ppn);
  assert(!pt[mapping.pti].present);
  pt[mapping.pti].writeable = 1;
  pt[mapping.pti].page_ppn = physical_page;
  pt[mapping.pti].present = 1;
  asm volatile ("movq %%cr3, %%rax; movq %%rax, %%cr3;" ::: "%rax");
}

void ArchMemory::unmapKernelPage(size_t virtual_page)
{
  ArchMemoryMapping mapping = resolveMapping(((uint64) VIRTUAL_TO_PHYSICAL_BOOT(kernel_page_map_level_4) / PAGE_SIZE),
                                             virtual_page);
  PageMapLevel4Entry* pml4 = kernel_page_map_level_4;
  assert(pml4[mapping.pml4i].present);
  PageDirPointerTableEntry *pdpt = (PageDirPointerTableEntry*) getIdentAddressOfPPN(pml4[mapping.pml4i].page_ppn);
  assert(pdpt[mapping.pdpti].pd.present);
  PageDirEntry *pd = (PageDirEntry*) getIdentAddressOfPPN(pdpt[mapping.pdpti].pd.page_ppn);
  assert(pd[mapping.pdi].pt.present);
  PageTableEntry *pt = (PageTableEntry*) getIdentAddressOfPPN(pd[mapping.pdi].pt.page_ppn);
  assert(pt[mapping.pti].present);
  pt[mapping.pti].present = 0;
  pt[mapping.pti].writeable = 0;
  PageManager::instance()->freePPN(pt[mapping.pti].page_ppn);
  asm volatile ("movq %%cr3, %%rax; movq %%rax, %%cr3;" ::: "%rax");
}

uint64 ArchMemory::getRootOfPagingStructure()
{
  return page_map_level_4_;
}

PageMapLevel4Entry* ArchMemory::getRootOfKernelPagingStructure()
{
  return kernel_page_map_level_4;
}

Mutex &ArchMemory::getArchMemoryLock() {
  return arch_memory_lock_;
}

size_t ArchMemory::getMappedPagesCount() {

  size_t page_counter = 1; // start with 1 since at least pml4 has to be mapped

  // PML4 -> PDPT -> PD -> PT -> PAGE

  auto *pml4 = (PageMapLevel4Entry*) getIdentAddressOfPPN(page_map_level_4_);
  for (uint64 pml4_counter = 0; pml4_counter < PAGE_MAP_LEVEL_4_ENTRIES/2; pml4_counter++) // going through pml4 table
  {
    if (pml4[pml4_counter].present == 1)
    {
      ++page_counter;
      auto *pdpt = (PageDirPointerTableEntry*) getIdentAddressOfPPN(pml4[pml4_counter].page_ppn);
      for (uint64 pdpt_counter = 0; pdpt_counter < PAGE_DIR_POINTER_TABLE_ENTRIES; pdpt_counter++) // going through pdpt table
      {
        if (pdpt[pdpt_counter].pd.present == 1)
        {
          ++page_counter;

          assert(pdpt[pdpt_counter].pd.size == 0);
          auto pd = (PageDirEntry*) getIdentAddressOfPPN(pdpt[pdpt_counter].pd.page_ppn);
          for (uint64 pd_counter = 0; pd_counter < PAGE_DIR_ENTRIES; pd_counter++)  // going through pd table
          {
            if (pd[pd_counter].pt.present == 1)
            {
              ++page_counter;
            }
          }
        }
      }
    }
  }

  return page_counter;
}

bool ArchMemory::handleCOW(size_t address, uint32 ppn) {

  assert(SwappingThread::instance()->getSwappingLock().isHeldBy(currentThread));
  assert(SwappingThread::instance()->getIPTLock().isHeldBy(currentThread));
  assert(SwappingThread::instance()->getSwapDeviceMapLock().isHeldBy(currentThread));
  assert(getArchMemoryLock().isHeldBy(currentThread));

  ArchMemoryMapping mapping = resolveMapping(address / PAGE_SIZE);

  if (mapping.pt == nullptr || mapping.pt[mapping.pti].cow == 0)
  {
    arch_memory_lock_.release();
    SwappingThread::instance()->getSwapDeviceMapLock().release();
    SwappingThread::instance()->getIPTLock().release();
    SwappingThread::instance()->getSwappingLock().release();
    PageManager::instance()->freePPN(ppn);
    return false;
  } else if(mapping.pt[mapping.pti].shared){
    
    mapping.pt[mapping.pti].present = 0;
    mapping.pt[mapping.pti].cow = 0;
    mapping.pt[mapping.pti].writeable = 1;

    mapping.pt[mapping.pti].present = 1;
    arch_memory_lock_.release();
    SwappingThread::instance()->getSwapDeviceMapLock().release();
    SwappingThread::instance()->getIPTLock().release();
    SwappingThread::instance()->getSwappingLock().release();
    PageManager::instance()->freePPN(ppn);
    return true;
  }

  size_t number_of_references = SwappingThread::instance()->getRefCountFromIPT(mapping.pt[mapping.pti].page_ppn);

  if (number_of_references > 1) {
    if(!(mapping.pt[mapping.pti].shared || mapping.pt[mapping.pti].map_private)){
      SwappingThread::instance()->insertIntoInvertedPageTable(ppn, this, mapping.pml4i, mapping.pdpti, mapping.pdi, mapping.pti);
      SwappingThread::instance()->removeFromInvertedPageTable(mapping.pt[mapping.pti].page_ppn, this);
    }
    auto new_entry = getIdentAddressOfPPN(ppn);
    auto existing_entry = getIdentAddressOfPPN(mapping.page_ppn);
    memcpy((void *) new_entry, (void *) existing_entry, PAGE_SIZE);
  }
  else if (number_of_references == 1) {
    PageManager::instance()->freePPN(ppn);
    ppn = mapping.page_ppn; // keep the previous page
  } else {
    PageManager::instance()->freePPN(ppn);
  }

  assert(number_of_references > 0 &&
         "reference count for a page should not be below one - for now");

  //TODO not sure if this works (present bit -> michael said it would)
  mapping.pt[mapping.pti].present = 0;

  mapping.pt[mapping.pti].page_ppn = ppn;
  mapping.pt[mapping.pti].cow = 0;
  mapping.pt[mapping.pti].writeable = 1;

  mapping.pt[mapping.pti].present = 1;

  getArchMemoryLock().release();
  SwappingThread::instance()->getIPTLock().release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getSwappingLock().release();
  return true;

}

bool ArchMemory::handleSwapped(size_t address, uint32 ppn) {
  assert(currentThread->holding_lock_list_ == nullptr && "Never hold locks in allocPPN!\n");


  SwappingThread::instance()->getSwappingLock().acquire();
  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  getArchMemoryLock().acquire();

  ArchMemoryMapping mapping = resolveMapping(address / PAGE_SIZE);

  if (mapping.pt == nullptr || mapping.pt[mapping.pti].swapped == 0) {
    return false;
  }

  auto currentUserThread = (UserThread*) currentThread;
  currentUserThread->userthread_swapping_lock.acquire();
  Condition swapping_done(&currentUserThread->userthread_swapping_lock, "ArchMemory::swapping_done");

  SwappingThread::instance()->requestSwapIn(mapping.pt[mapping.pti].page_ppn, ppn, swapping_done, currentUserThread->userthread_swapping_lock);

  SwappingThread::instance()->getSwappingActive().signal();
  debug(SWAPPING_THREAD, "SWAP IN REQUESTED by Thread %zu\n", currentThread->getTID());
  arch_memory_lock_.release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();
  SwappingThread::instance()->getSwappingLock().release();
  swapping_done.waitAndRelease();

  return true;
}