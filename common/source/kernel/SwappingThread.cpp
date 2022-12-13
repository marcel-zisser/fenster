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

SwappingThread *SwappingThread::instance_ = nullptr;

SwappingThread::SwappingThread() :
        Thread(nullptr, "SwappingThread", Thread::KERNEL_THREAD),
        swap_bitmap_lock_("SwappingThread::swap_bitmap_lock_"),
        ipt_lock_("SwappingThread::ipt_lock_"),
        swap_device_map_lock_("SwappingThread::swap_device_map_lock_"),
        swapping_lock_("SwappingThread::swapping_lock_"),
        swap_ref_count_lock_("SwappingThread::swap_ref_count_lock_"),
        swapping_start_(&swapping_lock_, "SwappingThread::swapping_start_")
{
  swapping_device_ = BDManager::getInstance()->getDeviceByNumber(3);
  swapping_device_->setBlockSize(PAGE_SIZE);

  number_of_swap_pages_ = swapping_device_->getNumBlocks();
  swap_usage_table_ = new Bitmap(number_of_swap_pages_);

  for(size_t i = 0; i < number_of_swap_pages_; i++)
  {
    swap_ref_counts_.push_back(0);
  }

  lowest_unreserved_swap_page_ = 0;
  current_pra_ = new RandomPRA();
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
  swapping_lock_.acquire();
  while (1)
  {
//    swapping_device_->setBlockSize(512);
//    char test[512] = "hiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegrias";
//    char testbuffer[512];
//    swapping_device_->writeData(0, 512, test);
//    swapping_device_->readData(0, 512, testbuffer);
//    debug(SWAPPING_THREAD, "Buffer %s\n", testbuffer);
//    swapping_device_->setBlockSize(512);

    swapping_start_.wait();

    for(auto request : swap_request_list_)
    {
      size_t ppn_to_evict = current_pra_->findPageToEvict();

      if (request.spn == -1ULL && request.ppn == -1ULL)
      {
        size_t spn = allocSPN();
        ipt_lock_.acquire();
        ustl::list<SwapMemoryMapping>& smm = inverted_page_table[ppn_to_evict];

        for(auto mapping: smm)
        {
          mapping.arch_mem_->getArchMemoryLock().acquire();
          PageTableEntry* pte = resolveInverseMapping(mapping);


          pte[mapping.pti_].present = 0;

          pte[mapping.pti_].page_ppn = spn;
          pte[mapping.pti_].swapped = 1;

          swap_device_map_lock_.acquire();
          insertIntoSwapDeviceMap(spn, mapping);
          swap_device_map_lock_.release();
          mapping.arch_mem_->getArchMemoryLock().release();
        }

        debug(SWAPPING_THREAD, "Writing content of PPN %ld to SPN %zu\n", ppn_to_evict, spn);
        swapping_device_->writeData(
                spn*PAGE_SIZE,
                PAGE_SIZE,
                (char*)ArchMemory::getIdentAddressOfPPN(ppn_to_evict));

        ipt_lock_.release();
        PageManager::instance()->freePPN(ppn_to_evict);

      } else {
        debug(SWAPPING_THREAD, "Writing content of SPN %ld to PPN %zu\n", request.spn, request.ppn);
        ustl::list<SwapMemoryMapping>& amm = swap_device_map_[request.spn];

        for(auto mapping : amm)
        {
          mapping.arch_mem_->getArchMemoryLock().acquire();
          PageTableEntry* pte = resolveInverseMapping(mapping);

          pte[mapping.pti_].page_ppn = request.ppn;
          pte[mapping.pti_].swapped = 0;
          pte[mapping.pti_].present = 1;
          mapping.arch_mem_->getArchMemoryLock().release();

          getSwapDeviceMapLock().acquire();
          removeFromSwapDeviceMap(request.spn, mapping.arch_mem_);
          getSwapDeviceMapLock().release();

        }

        char* page_content = (char*)ArchMemory::getIdentAddressOfPPN(request.ppn);
        swapping_device_->readData(request.spn*PAGE_SIZE, PAGE_SIZE, page_content);
      }
      request.swapping_done_.signal();
    }

    swap_request_list_.clear();
    // OOMKiller::instance()->getKeepAliveList().clear();
    debug(SWAPPING_THREAD, "Swapping done!\n");
    Scheduler::instance()->yield();
  }
}

void SwappingThread::requestSwapOut(Condition &swapping_done) {
  swap_request_list_.push_back({-1ULL, -1ULL, swapping_done});
  // OOMKiller::instance()->getKeepAliveList().push_back(pid);
}

void SwappingThread::requestSwapIn(size_t spn, size_t ppn, Condition &swapping_done)
{
  swap_request_list_.push_back({spn, ppn, swapping_done});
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
      OOMKiller::instance()->getOomKillerLock().acquire();
      OOMKiller::instance()->getOomKillerStart().signal();
      OOMKiller::instance()->getOomKillerDone().waitAndRelease();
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

void SwappingThread::insertIntoInvertedPageTable(size_t ppn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti) {
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while inserting!");
  debug(SWAPPING_THREAD, "Inserting physical memory mapping for PPN %zu.\n", ppn);
  if(inverted_page_table.count(ppn) == 0)
  {
    inverted_page_table[ppn] = ustl::list<SwapMemoryMapping>();
  }
  SwapMemoryMapping mapping(arch_mem, pml4i, pdpti, pdi, pti);
  inverted_page_table[ppn].push_back(SwapMemoryMapping(arch_mem, pml4i, pdpti, pdi, pti));
}

void SwappingThread::removeFromInvertedPageTable(size_t ppn, ArchMemory *arch_mem) {
  assert(getIPTLock().isHeldBy(currentThread) && "IPT Lock must be held while removing!");

  if(inverted_page_table.count(ppn) == 0)
  {
    assert(false && "Trying to remove mapping from unmapped page!");
  }

  ustl::list<SwapMemoryMapping>& mapping_list = inverted_page_table[ppn];
  for(auto& ipt_entry : mapping_list)
  {
    if(ipt_entry.arch_mem_->page_map_level_4_ == arch_mem->page_map_level_4_)
    {
      debug(SWAPPING_THREAD, "Removing physical memory mapping for PPN %zu.\n", ppn);
      mapping_list.remove(ipt_entry);
      break;
    }
  }

  if(inverted_page_table[ppn].empty())
  {
    inverted_page_table.erase(ppn);
    PageManager::instance()->freePPN(ppn);
  }
}

size_t SwappingThread::getRefCountFromIPT(size_t ppn) {
  if(inverted_page_table.count(ppn) != 0)
  {
    return inverted_page_table[ppn].size();
  }

  return 0;
}

PageReplacementAlgorithm *SwappingThread::getCurrentPra() const {
  return current_pra_;
}

ustl::list<uint16> &SwappingThread::getSwapRefCounts() {
  return swap_ref_counts_;
}

Mutex &SwappingThread::getSwapRefLock() {
  return swap_ref_count_lock_;
}

size_t SwappingThread::incrementSwapRefCount(size_t index) {

  assert(swap_ref_count_lock_.isHeldBy(currentThread));
  assert(swap_ref_counts_[index] > 0);

  return ++swap_ref_counts_[index];

}

size_t SwappingThread::decreaseSwapRefCount(size_t index) {
  assert(swap_ref_count_lock_.isHeldBy(currentThread));
  assert(swap_ref_counts_[index] > 1);

  return --swap_ref_counts_[index];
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

  debug(SWAPPING_THREAD, "Removing SPN %ld from Swap Device Map.\n", spn);
  if(swap_device_map_.count(spn) == 0)
  {
    assert(false && "Trying to remove mapping from unused swap page!");
  }
  ustl::list<SwapMemoryMapping>& mapping_list = swap_device_map_[spn];
  for(auto& mapping : mapping_list)
  {
    if(mapping.arch_mem_->page_map_level_4_ == arch_mem->page_map_level_4_)
    {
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

Mutex &SwappingThread::getSwapDeviceMapLock() {
  return swap_device_map_lock_;
}

ustl::map<size_t, ustl::list<SwapMemoryMapping>> &SwappingThread::getInvertedPageTable() {
  return inverted_page_table;
}

SwapMemoryMapping::SwapMemoryMapping(ArchMemory* arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti)
      : arch_mem_(arch_mem), pml4i_(pml4i), pdpti_(pdpti), pdi_(pdi), pti_(pti)
{}

bool SwapMemoryMapping::operator==(const SwapMemoryMapping &rhs) const {
  return arch_mem_->page_map_level_4_ == rhs.arch_mem_->page_map_level_4_ &&
         pml4i_ == rhs.pml4i_ &&
         pdpti_ == rhs.pdpti_ &&
         pdi_ == rhs.pdi_ &&
         pti_ == rhs.pti_;
}

