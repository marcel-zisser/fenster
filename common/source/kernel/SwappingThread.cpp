//
// Created by nico on 01.12.22.
//
#include "SwappingThread.h"
#include "Scheduler.h"
#include "debug.h"
#include "RandomPRA.h"
#include "ProcessRegistry.h"
#include "PageManager.h"
#include "Loader.h"
#include "OOMKiller.h"
#include "ArchThreads.h"
#include "AgingPRA.h"

SwappingThread *SwappingThread::instance_ = nullptr;
size_t SwappingThread::SWAP_OUTS = 0;
size_t SwappingThread::SWAP_INS = 0;

SwappingThread::SwappingThread() :
        Thread(nullptr, "SwappingThread", Thread::KERNEL_THREAD),
        swap_bitmap_lock_("SwappingThread::swap_bitmap_lock_"),
        ipt_lock_("SwappingThread::ipt_lock_"),
        swap_device_map_lock_("SwappingThread::swap_device_map_lock_"),
        swapping_lock_("SwappingThread::swapping_lock_"),
        swapping_start_(&swapping_lock_, "SwappingThread::swapping_start_")
{
  swapping_device_ = BDManager::getInstance()->getDeviceByNumber(3);
  swapping_device_->setBlockSize(PAGE_SIZE);

  number_of_swap_pages_ = swapping_device_->getNumBlocks();
  swap_usage_table_ = new Bitmap(number_of_swap_pages_);
  lowest_unreserved_swap_page_ = 0;

  //current_pra_ = new RandomPRA();
  current_pra_ = new AgingPRA();
//  current_pra_ = nullptr;
  debug(SWAPPING_THREAD, "Swapping Thread Created\n");
}

SwappingThread *SwappingThread::instance() {
  if (unlikely(!instance_))
    instance_ = new SwappingThread();
  return instance_;
}

SwappingThread::~SwappingThread()
{
  assert(false && "SwappingThread destruction means that you probably have accessed an invalid pointer somewhere.");
}

void SwappingThread::kill()
{
  assert(false && "SwappingThread destruction means that you probably have accessed an invalid pointer somewhere.");
}

void SwappingThread::Run()
{
  getSwappingLock().acquire();
  while (true)
  {
    debug(SWAPPING_THREAD, "Swapping Thread going to sleep\n");
    swapping_start_.wait();
    debug(SWAPPING_THREAD, "Swapping Thread woke up for %zu requests\n", swap_request_list_.size());
    // TODO TUTOR [SWAP] You could pop one request and immediately release the queue lock
    while(swap_request_list_.size() != 0)
    {
      auto request = swap_request_list_.front();
      getSwappingLock().release();

      getIPTLock().acquire();
      getSwapDeviceMapLock().acquire();

      if (request.spn == -1ULL && request.ppn == -1ULL){
        // This is the swap out case

        size_t ppn_to_evict = current_pra_->findPageToEvict();

        if (ppn_to_evict == 0){
          getSwapDeviceMapLock().release();
          getIPTLock().release();
          request.local_swapping_lock_.acquire();
          request.swapping_done_.signal();
          request.local_swapping_lock_.release();
          getSwappingLock().acquire();
          swap_request_list_.pop_front();
          continue;
        }

        size_t spn = allocSPN();
        debug(SWAPPING_THREAD, "Started MappingUpdate %zu size %lu.\n", ppn_to_evict, inverted_page_table[ppn_to_evict].size());

        auto copy_IPT = inverted_page_table[ppn_to_evict];
        
        for(auto mapping: copy_IPT)
        {
          if(mapping.arch_mem_ != nullptr){
            assert(mapping.shm_obj_ == nullptr);
            mapping.arch_mem_->getArchMemoryLock().acquire();
            PageTableEntry* pte = resolveInverseMapping(mapping);
            //debug(SWAPPING_THREAD, "Found Mapping %zu PTE: %p present: %zu swapped: %zu.\n", ppn_to_evict , pte, pte[mapping.pti_].present, pte[mapping.pti_].swapped);
            //assert(pte[mapping.pti_].swapped == 0);
            if (pte != nullptr && pte[mapping.pti_].present == 1 && pte[mapping.pti_].swapped == 0)
            {
              pte[mapping.pti_].present = 0;
              insertIntoSwapDeviceMap(spn, mapping);
              pte[mapping.pti_].page_ppn = spn;
              pte[mapping.pti_].swapped = 1;
              removeFromInvertedPageTable(ppn_to_evict, mapping.arch_mem_);
            }
            //debug(SWAPPING_THREAD, "COW %ld PML4i %ld PDPTi %ld PD %ld PTi %ld AM %p\n",  pte[mapping.pti_].cow, mapping.pml4i_, mapping.pdpti_, mapping.pdi_, mapping.pti_, mapping.arch_mem_);
            mapping.arch_mem_->getArchMemoryLock().release();
          } else {
            assert(mapping.shm_obj_ != nullptr);
            mapping.shm_obj_->getSharedPPNsLock().acquire();
            if(mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).present_ == 1 && 
               mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).swapped_ == 0){

              mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).present_ = 0;
              insertIntoSwapDeviceMap(spn, mapping);
              mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).ppn_ = spn;
              mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).swapped_ = true;
              removeFromInvertedPageTable(ppn_to_evict, mapping.shm_obj_);
              mapping.shm_obj_->getSharedPPNsLock().release();

            }
          }
        }
        debug(SWAPPING_THREAD, "Ended MappingUpdate %zu.\n", ppn_to_evict);
        // TODO writing to early -> but moving this causes invalid op code assert
        uint32 written = -1U;
        do {
          written = swapping_device_->writeData(
                  spn * PAGE_SIZE,
                  PAGE_SIZE,
                  (char *) ArchMemory::getIdentAddressOfPPN(ppn_to_evict));
        } while(written == -1U);

        assert(written != -1U);
        debug(SWAPPING_THREAD, "Writing content of PPN %ld to SPN %zu\n", ppn_to_evict, spn);

        if (!inverted_page_table[ppn_to_evict].empty()){
          for (SwapMemoryMapping map : inverted_page_table[ppn_to_evict]){
            PageTableEntry* pte = resolveInverseMapping(map);

            debug(SWAPPING_THREAD, "NFP %p %d %d %ld\n", pte , pte[map.pti_].page_ppn, pte[map.pti_].swapped , map.pml4i_);
            debug(SWAPPING_THREAD, "NFP COW %ld PML4i %ld PDPTi %ld PD %ld PTi %ld AM %p\n",  pte[map.pti_].cow, map.pml4i_, map.pdpti_, map.pdi_, map.pti_, map.arch_mem_);
          }

        }
        assert(inverted_page_table[ppn_to_evict].empty());

        if(inverted_page_table[ppn_to_evict].empty())
        {
          inverted_page_table.erase(ppn_to_evict);
        }

        memset((void*)ArchMemory::getIdentAddressOfPPN(ppn_to_evict), 0xFF, PAGE_SIZE);
        *request.return_ppn = ppn_to_evict;
        SWAP_OUTS++;
      } else {
        // This is the swap in case

        if (swap_device_map_[request.spn].size() == 0){
          PageManager::instance()->freePPN(request.ppn);
          getSwapDeviceMapLock().release();
          getIPTLock().release();
          request.local_swapping_lock_.acquire();
          request.swapping_done_.signal();
          request.local_swapping_lock_.release();
          getSwappingLock().acquire();
          swap_request_list_.pop_front();
          continue;
        }

        uint32 read = -1U;
        do {
          read = swapping_device_->readData(
                  request.spn * PAGE_SIZE,
                  PAGE_SIZE,
                  (char *) ArchMemory::getIdentAddressOfPPN(request.ppn));
        } while(read == -1U);

        assert(read != -1U);
        debug(SWAPPING_THREAD, "Writing content of SPN %ld to PPN %zu\n", request.spn, request.ppn);

        auto copy_SwapDevice = swap_device_map_[request.spn];
        for(auto mapping : copy_SwapDevice) {
          if(mapping.arch_mem_ != nullptr){
            assert(mapping.shm_obj_ == nullptr);
            mapping.arch_mem_->getArchMemoryLock().acquire();
            PageTableEntry *pte = resolveInverseMapping(mapping);
            // maybe assert this
            if (pte != nullptr &&
                pte[mapping.pti_].present == 0 &&
                pte[mapping.pti_].swapped == 1 &&
                pte[mapping.pti_].page_ppn == request.spn)
            {
              pte[mapping.pti_].page_ppn = request.ppn;
              pte[mapping.pti_].swapped = 0;
              pte[mapping.pti_].user_access = 1;
              insertIntoInvertedPageTable(request.ppn, mapping);
              removeFromSwapDeviceMap(request.spn, mapping.arch_mem_);
              pte[mapping.pti_].present = 1;
            }

            mapping.arch_mem_->getArchMemoryLock().release();
          } else {
            assert(mapping.shm_obj_ != nullptr);
            if(mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).present_ == 0 && 
               mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).swapped_ == 1 &&
               mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).ppn_ == request.spn) {

              mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).ppn_ = request.ppn;
              mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).swapped_ = 0;
              insertIntoInvertedPageTable(request.ppn, mapping);
              removeFromSwapDeviceMap(request.spn, mapping.shm_obj_);
              mapping.shm_obj_->getSharedPPNs().at(mapping.shm_index_).present_ = 1;
            }
          }
        }
        SWAP_INS++;
      }
      getSwapDeviceMapLock().release();
      getIPTLock().release();
      request.local_swapping_lock_.acquire();
      request.swapping_done_.signal();
      request.local_swapping_lock_.release();
      getSwappingLock().acquire();
      swap_request_list_.pop_front();
    }

    //swap_request_list_.clear();
    // OOMKiller::instance()->getKeepAliveList().clear();
    debug(SWAPPING_THREAD, "Swapping done!\n");
  }
}

void SwappingThread::requestSwapOut(uint32*return_ppn, Condition &swapping_done, Mutex &local_swapping_lock) {
  assert(getSwappingLock().heldBy() == currentThread);
  swap_request_list_.push_back({-1ULL, -1ULL, return_ppn, swapping_done, local_swapping_lock});
  // OOMKiller::instance()->getKeepAliveList().push_back(pid);
}

void SwappingThread::requestSwapIn(size_t spn, size_t ppn, Condition &swapping_done, Mutex &local_swapping_lock)
{
  assert(getSwappingLock().heldBy() == currentThread);
  swap_request_list_.push_back({spn, ppn, nullptr, swapping_done, local_swapping_lock});
}

PageTableEntry* SwappingThread::resolveInverseMapping(SwapMemoryMapping mapping)
{
  auto pml4 = (PageMapLevel4Entry*) ArchMemory::getIdentAddressOfPPN(mapping.arch_mem_->page_map_level_4_);

  if(pml4[mapping.pml4i_].present) {
    auto pdpt_ppn = pml4[mapping.pml4i_].page_ppn;
    auto pdpt = (PageDirPointerTableEntry *) ArchMemory::getIdentAddressOfPPN(pdpt_ppn);

    if (pdpt[mapping.pdpti_].pd.present) {
      auto pd_ppn = pdpt[mapping.pdpti_].pd.page_ppn;
      auto pd = (PageDirEntry *) ArchMemory::getIdentAddressOfPPN(pd_ppn);

      if (pd[mapping.pdi_].pt.present) {
        auto pt_ppn = pd[mapping.pdi_].pt.page_ppn;
        auto pt = (PageTableEntry *) ArchMemory::getIdentAddressOfPPN(pt_ppn);

        return pt;
      }
    }
  }
  return nullptr;
}

Bitmap *SwappingThread::getSwapUsageTable() {
  return swap_usage_table_;
}

Mutex &SwappingThread::getIPTLock() {
  return ipt_lock_;
}

Mutex &SwappingThread::getSwappingLock() {
  return swapping_lock_;
}

Mutex &SwappingThread::getSwapDeviceMapLock() {
  return swap_device_map_lock_;
}

Condition &SwappingThread::getSwappingActive() {
  return swapping_start_;
}

bool SwappingThread::reserveSwapPages(uint32 spn, uint32 num)
{
  assert(swap_bitmap_lock_.heldBy() == currentThread);
  if (spn < number_of_swap_pages_ && !swap_usage_table_->getBit(spn))
  {
    if (num == 1 || reserveSwapPages(spn + 1, num - 1))
    {
      swap_usage_table_->setBit(spn);
      return true;
    }
  }
  return false;
}

size_t SwappingThread::allocSPN(size_t page_size) {
  uint32 p;
  uint32 found = 0;

  assert((page_size % PAGE_SIZE) == 0);

  do {
    swap_bitmap_lock_.acquire();

    for (p = lowest_unreserved_swap_page_; !found && (p < number_of_swap_pages_); ++p) {
      if ((p % (page_size / PAGE_SIZE)) != 0)
        continue;
      if (reserveSwapPages(p, page_size / PAGE_SIZE))
        found = p;
    }

    while ((lowest_unreserved_swap_page_ < number_of_swap_pages_) && swap_usage_table_->getBit(lowest_unreserved_swap_page_))
      ++lowest_unreserved_swap_page_;

    swap_bitmap_lock_.release();

    if (found == 0)
    {
        assert(false && "Ran out of Swap Pages!");
//      TODO: Implement OOMKiller
//      OOMKiller::instance()->getOomKillerLock().acquire();
//      OOMKiller::instance()->getOomKillerStart().signal();
//      OOMKiller::instance()->getOomKillerDone().waitAndRelease();
    }

  } while (found == 0);

  return found;
}

void SwappingThread::freeSPN(uint32 swap_page_number, uint32 page_size) {
  assert((page_size % PAGE_SIZE) == 0);

  swap_bitmap_lock_.acquire();
  if (swap_page_number < lowest_unreserved_swap_page_)
    lowest_unreserved_swap_page_ = swap_page_number;
  for (uint32 p = swap_page_number; p < (swap_page_number + page_size / PAGE_SIZE); ++p)
  {
    assert(swap_usage_table_->getBit(p) && "Double free SPN");
    swap_usage_table_->unsetBit(p);
  }
  swap_bitmap_lock_.release();
}

void SwappingThread::insertIntoInvertedPageTable(size_t ppn, SwapMemoryMapping mapping) {
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while inserting!");
  PageTableEntry* pte = resolveInverseMapping(mapping);
  assert(pte[mapping.pti_].swapped==0);
  debug(SWAPPING_THREAD, "Inserting physical memory mapping for PPN %zu with PML4 %zu.\n", ppn, mapping.arch_mem_->page_map_level_4_);
  insertIntoInvertedPageTable(ppn, mapping.arch_mem_, mapping.pml4i_, mapping.pdpti_, mapping.pdi_, mapping.pti_);
}

void SwappingThread::insertIntoInvertedPageTable(size_t ppn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti, SharedMemoryObject* shm_obj, size_t shm_index) {
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while inserting!");
  assert(arch_mem != nullptr);
  debug(SWAPPING_THREAD, "Inserting physical memory mapping for PPN %zu with PML4 %zu.\n", ppn, arch_mem->page_map_level_4_);

  SwapMemoryMapping mapping;

  if(shm_obj == nullptr){
    mapping = SwapMemoryMapping(arch_mem, pml4i, pdpti, pdi, pti);
    assert(mapping.shm_obj_ == nullptr);
    PageTableEntry* pte = resolveInverseMapping(mapping);
    assert(pte[mapping.pti_].swapped == 0);
  } else {
    mapping = SwapMemoryMapping(arch_mem, pml4i, pdpti, pdi, pti, shm_obj, shm_index);
    PageTableEntry* pte = resolveInverseMapping(mapping);
    assert(pte[mapping.pti_].swapped == 0);
  }
  if(inverted_page_table.count(ppn) == 0)
  {
    inverted_page_table[ppn] = ustl::list<SwapMemoryMapping>();
  }
  for (auto mapping_list : inverted_page_table[ppn]){
    if (mapping_list.arch_mem_ == arch_mem){
      size_t shifted = pti << 12 | pdi << 21 | pdpti << 30 | (size_t)pml4i << 39;
      debug(SWAPPING_THREAD, "VPN %zx\n", (void*)shifted);
    }
    assert(mapping_list.arch_mem_ != arch_mem);
  }

  inverted_page_table[ppn].push_back(mapping);
  size_t age = 1 << 31;
  inverted_page_table_copy_[ppn] = PRAMetaData(age, true);
}

// void SwappingThread::insertIntoInvertedPageTable(size_t ppn, SharedMemoryObject* shm_obj, size_t shm_index){
//   assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while inserting!");
//   debug(SWAPPING_THREAD, "Inserting shared physical memory mapping for PPN %zu with shm_obj %p.\n", ppn, shm_obj);
//   SwapMemoryMapping new_mapping = SwapMemoryMapping(shm_obj, shm_index);
//   inverted_page_table[ppn].push_back(new_mapping);
//   size_t age = 1 << 31;
//   inverted_page_table_copy_[ppn] = PRAMetaData(age, true);
// }


void SwappingThread::removeFromInvertedPageTable(size_t ppn, ArchMemory *arch_mem) {
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while removing!");
//  debug(SWAPPING_THREAD, "Removing mapping for PPN %zu\n", ppn);

  if(inverted_page_table.count(ppn) == 0)
  {
    assert(false && "Trying to remove mapping from unmapped page!");
  }

  ustl::list<SwapMemoryMapping>& mapping_list = inverted_page_table[ppn];
  for(auto& ipt_entry : mapping_list)
  {
    if(ipt_entry.arch_mem_ == arch_mem)
    {
      debug(SWAPPING_THREAD, "Removing Mapping %d\n", ppn);
      mapping_list.remove(ipt_entry);
      break;
    }
  }
  inverted_page_table_copy_[ppn].in_page_table_ = false;
  inverted_page_table_copy_[ppn].age_ = 0;
  // copyInvertedPageTable();
}

void SwappingThread::removeFromInvertedPageTable(size_t ppn, SharedMemoryObject* shm_obj){
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while removing!");
  if(inverted_page_table.count(ppn) == 0)
  {
    assert(false && "Trying to remove mapping from unmapped page!");
  }
  ustl::list<SwapMemoryMapping>& mapping_list = inverted_page_table[ppn];
  auto copy = mapping_list;
  for(auto& ipt_entry : copy)
  {
    if(ipt_entry.shm_obj_ == shm_obj)
    {
      debug(SWAPPING_THREAD, "Removing shm Mapping %d %p %p\n", ppn, ipt_entry.shm_obj_, mapping_list);
      debug(SWAPPING_THREAD, "%p\n", mapping_list.at(0).shm_obj_);
      debug(SHARED_MEM, "sess\n");
      mapping_list.remove(ipt_entry);
      break;
    }
  }
  inverted_page_table_copy_[ppn].in_page_table_ = false;
  inverted_page_table_copy_[ppn].age_ = 0;
}

void SwappingThread::eraseAndFreeFromIPT(size_t ppn){
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while removing!");

  if(inverted_page_table[ppn].empty())
  {
    inverted_page_table.erase(ppn);
    PageManager::instance()->freePPN(ppn);
  }
}

size_t SwappingThread::getRefCountFromIPT(size_t ppn) {
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while removing!");

  if(inverted_page_table.count(ppn) != 0)
  {
    return inverted_page_table[ppn].size();
  }

  return 0;
}

PageReplacementAlgorithm *SwappingThread::getCurrentPra() const {
  return current_pra_;
}

void SwappingThread::insertIntoSwapDeviceMap(size_t spn, SwapMemoryMapping mapping) {
  assert(swap_device_map_lock_.isHeldBy(currentThread));
  debug(SWAPPING_THREAD, "Inserting swap map for SPN %ld.\n", spn);
  if(swap_device_map_.count(spn) == 0)
  {
    swap_device_map_[spn] = ustl::list<SwapMemoryMapping>();
  }

  swap_device_map_[spn].push_back(mapping);
}

void SwappingThread::insertIntoSwapDeviceMap(size_t spn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi,
                                             uint16 pti) {
  insertIntoSwapDeviceMap(spn, {arch_mem, pml4i, pdpti, pdi, pti});
}

void SwappingThread::removeFromSwapDeviceMap(size_t spn, ArchMemory *arch_mem) {
  assert(swap_device_map_lock_.isHeldBy(currentThread));

  if(swap_device_map_.count(spn) == 0)
  {
    assert(false && "Trying to remove mapping from unused swap page!");
  }
  ustl::list<SwapMemoryMapping>& mapping_list = swap_device_map_[spn];
  for(auto& mapping : mapping_list)
  {
    if(mapping.arch_mem_->page_map_level_4_ == arch_mem->page_map_level_4_)
    {
      debug(SWAPPING_THREAD, "Removing SPN from swap device %ld.\n", spn);
      mapping_list.remove(mapping);
      break;
    }
  }

  if(swap_device_map_[spn].empty())
  {
    swap_device_map_.erase(spn);
    freeSPN(spn);
  }
}

void SwappingThread::removeFromSwapDeviceMap(size_t spn, SharedMemoryObject *shm_obj) {
  assert(swap_device_map_lock_.isHeldBy(currentThread));

  if(swap_device_map_.count(spn) == 0)
  {
    assert(false && "Trying to remove mapping from unused swap page!");
  }
  ustl::list<SwapMemoryMapping>& mapping_list = swap_device_map_[spn];
  for(auto& mapping : mapping_list)
  {
    if(mapping.shm_obj_ == shm_obj)
    {
      debug(SWAPPING_THREAD, "Removing SPN from swap device %ld.\n", spn);
      mapping_list.remove(mapping);
      break;
    }
  }

  if(swap_device_map_[spn].empty())
  {
    swap_device_map_.erase(spn);
    freeSPN(spn);
  }
}

ustl::map<size_t, ustl::list<SwapMemoryMapping>> &SwappingThread::getInvertedPageTable() {
  return inverted_page_table;
}

ustl::map<size_t, ustl::list<SwapMemoryMapping>> *SwappingThread::getInvertedPageTablePointer() {
  return &inverted_page_table;
}

ustl::map<size_t, ustl::list<SwapMemoryMapping>> &SwappingThread::getSwapDeviceMap() {
  return swap_device_map_;
}

SwapMemoryMapping::SwapMemoryMapping(ArchMemory* arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti)
      :  pml4i_(pml4i), pdpti_(pdpti), pdi_(pdi), pti_(pti), shm_obj_(nullptr)
{
  arch_mem_ = arch_mem;
}

SwapMemoryMapping::SwapMemoryMapping(ArchMemory* arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti, SharedMemoryObject* shm_obj, size_t index) 
      : arch_mem_(arch_mem), pml4i_(pml4i), pdpti_(pdpti), pdi_(pdi), pti_(pti), shm_obj_(shm_obj), shm_index_(index){

}

bool SwapMemoryMapping::operator==(const SwapMemoryMapping &rhs) const {
  return arch_mem_ == rhs.arch_mem_ &&
         pml4i_ == rhs.pml4i_ &&
         pdpti_ == rhs.pdpti_ &&
         pdi_ == rhs.pdi_ &&
         pti_ == rhs.pti_ &&
         shm_obj_ == rhs.shm_obj_ &&
         shm_index_ == rhs.shm_index_;
}


PRAMetaData *SwappingThread::getPRAMetaData(){
  return inverted_page_table_copy_;
}

void SwappingThread::resetSwapStats(){
  SWAP_INS = 0;
  SWAP_OUTS = 0;
}

void SwappingThread::swapPRA(){
  getSwappingLock().acquire();
  getIPTLock().acquire();
  getSwapDeviceMapLock().acquire();
  auto old_pra = current_pra_;

  switch(old_pra->getPRA()){
    case PageReplacementAlgorithm::PRAs::Random:
      current_pra_ = new AgingPRA();
      break;
    case PageReplacementAlgorithm::PRAs::Aging:
      current_pra_ = new RandomPRA();
      break;

    default:
      break;
  }

  debug(SWAPPING_THREAD, "SWAPPED PRA TO %lu\n", current_pra_->getPRA());

  delete old_pra;
  getSwapDeviceMapLock().release();
  getIPTLock().release();
  getSwappingLock().release();
}