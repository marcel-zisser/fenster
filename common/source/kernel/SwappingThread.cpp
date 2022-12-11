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
        lock_("SwappingThread::lock_"),
        ipt_lock_("SwappingThread::ipt_lock_"),
        swapping_lock_("SwappingThread::swapping_lock_"),
        swapping_start_(&swapping_lock_, "SwappingThread::swapping_start_")
{
  swapping_device_ = BDManager::getInstance()->getDeviceByNumber(3);
  swapping_device_->setBlockSize(PAGE_SIZE);

  number_of_swap_pages_ = swapping_device_->getNumBlocks();
  swap_usage_table_ = new Bitmap(number_of_swap_pages_);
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
//    char test[] = "hiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegrias";
//    char buffer[512];
//    swapping_device_->writeData(0, 512, test);
//    swapping_device_->readData(0, 512, buffer);
//    debug(SWAPPING_THREAD, "Buffer %s\n", buffer);

    swapping_start_.wait();

    debug(SWAPPING_THREAD, "Number of requests: %ld\n", swap_request_list_.size());

    for(auto request : swap_request_list_)
    {
      size_t ppn_to_evict = current_pra_->findPageToEvict();

      if (request.spn == -1ULL && request.ppn == -1ULL)
      {
        debug(SWAPPING_THREAD, "Found request to evict page: %ld.\n", ppn_to_evict);
        ustl::list<SwapMemoryMapping>& amm = inverted_page_table[ppn_to_evict];
        size_t spn = allocSPN();

        for(auto mapping: amm)
        {
          PageTableEntry pte = resolveInverseMapping(mapping);
          pte.present = 0;
          pte.swapped = 1;
          char* page_content = (char*)ArchMemory::getIdentAddressOfPPN(pte.page_ppn);
          pte.page_ppn = spn;

          swapping_device_->writeData(spn*PAGE_SIZE, PAGE_SIZE, page_content);
        }

      } else
      {
        debug(SWAPPING_THREAD, "Found request to swap in page: %ld.\n", request.spn);
        size_t spn = request.spn;
        ustl::list<SwapMemoryMapping>& amm = swap_device_map_[spn];

        for(auto mapping : amm)
        {
          PageTableEntry pte = resolveInverseMapping(mapping);
          char* page_content = (char*)ArchMemory::getIdentAddressOfPPN(request.ppn);
          swapping_device_->readData(spn*PAGE_SIZE, PAGE_SIZE, page_content);
          freeSPN(pte.page_ppn);
          pte.page_ppn = request.ppn;
          pte.swapped = 0;
          pte.present = 1;
        }
      }
      request.swapping_done_.signal();

    }

    swap_request_list_.clear();
    // OOMKiller::instance()->getKeepAliveList().clear();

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

PageTableEntry SwappingThread::resolveInverseMapping(SwapMemoryMapping mapping)
{
  auto pml4 = (PageMapLevel4Entry*) ArchMemory::getIdentAddressOfPPN(mapping.page_map_level_4);

  if(pml4[mapping.pml4i].present) {
    auto pdpt_ppn = pml4[mapping.pml4i].page_ppn;
    auto pdpt = (PageDirPointerTableEntry *) ArchMemory::getIdentAddressOfPPN(pdpt_ppn);

    if (pdpt[mapping.pdpti].pd.present) {
      auto pd_ppn = pdpt[mapping.pdpti].pd.page_ppn;
      auto pd = (PageDirEntry *) ArchMemory::getIdentAddressOfPPN(pd_ppn);

      if (pd[mapping.pdi].pt.present) {
        auto pt_ppn = pd[mapping.pdi].pt.page_ppn;
        auto pt = (PageTableEntry *) ArchMemory::getIdentAddressOfPPN(pt_ppn);

        return pt[mapping.pti];
      }
    }
  }
  return PageTableEntry();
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
  assert(lock_.heldBy() == currentThread);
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
    lock_.acquire();

    for (p = lowest_unreserved_swap_page_; !found && (p < number_of_swap_pages_); ++p) {
      if ((p % (page_size / PAGE_SIZE)) != 0)
        continue;
      if (reserveSwapPages(p, page_size / PAGE_SIZE))
        found = p;
    }

    while ((lowest_unreserved_swap_page_ < number_of_swap_pages_) && swap_usage_table_->getBit(lowest_unreserved_swap_page_))
      ++lowest_unreserved_swap_page_;

    lock_.release();

    if (found == 0)
    {
      OOMKiller::instance()->getOomKillerLock().acquire();
      OOMKiller::instance()->getOomKillerStart().signal();
      OOMKiller::instance()->getOomKillerDone().waitAndRelease();
    }

  } while (found == 0);

  return 0;
}

void SwappingThread::freeSPN(uint32 swap_page_number, uint32 page_size) {
  assert((page_size % PAGE_SIZE) == 0);

  memset((void*)ArchMemory::getIdentAddressOfPPN(swap_page_number), 0xFF, page_size);

  lock_.acquire();
  if (swap_page_number < lowest_unreserved_swap_page_)
    lowest_unreserved_swap_page_ = swap_page_number;
  for (uint32 p = swap_page_number; p < (swap_page_number + page_size / PAGE_SIZE); ++p)
  {
    assert(swap_usage_table_->getBit(p) && "Double free SPN");
    swap_usage_table_->unsetBit(p);
  }
  lock_.release();
}

void SwappingThread::insertIntoInvertedPageTable(size_t ppn, uint64 page_map_level_4, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti) {
  debug(SWAPPING_THREAD, "Inserting physical memory mapping for PPN %ld.\n", ppn);
  if(inverted_page_table.count(ppn) == 0)
  {
    inverted_page_table[ppn] = ustl::list<SwapMemoryMapping>();
  }
  inverted_page_table[ppn].push_back(SwapMemoryMapping(page_map_level_4, pml4i, pdpti, pdi, pti));
}

void SwappingThread::removeFromInvertedPageTable(size_t ppn, size_t page_map_level_4) {
  debug(SWAPPING_THREAD, "Removing physical memory mapping for PPN %ld.\n", ppn);
  if(inverted_page_table.count(ppn) == 0)
  {
    assert(false && "Trying to remove mapping from unmapped page!");
  }
  ustl::list<SwapMemoryMapping>& mapping_list = inverted_page_table[ppn];
  for(auto& mapping : mapping_list)
  {
    if(mapping.page_map_level_4 == page_map_level_4)
    {
      mapping_list.remove(mapping);
      break;
    }
  }

  if(inverted_page_table.count(ppn) == 0)
  {
    inverted_page_table.erase(ppn);
  }
}

void SwappingThread::removeFromInvertedPageTable(size_t page_map_level_4) {
  debug(SWAPPING_THREAD, "Removing all physical memory mapping for PID %ld.\n", page_map_level_4);

  for(auto& physical_mapping : inverted_page_table)
  {
    for(auto& list_entry : physical_mapping.second)
    {
      if(list_entry.page_map_level_4 == page_map_level_4)
      {
        physical_mapping.second.remove(list_entry);
      }
    }
    if(physical_mapping.second.empty())
    {
      inverted_page_table.erase(physical_mapping.first);
    }
  }
}

PageReplacementAlgorithm *SwappingThread::getCurrentPra() const {
  return current_pra_;
}

SwapMemoryMapping::SwapMemoryMapping(uint64 page_map_level_4, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti)
      : page_map_level_4(page_map_level_4), pml4i(pml4i), pdpti(pdpti), pdi(pdi), pti(pti)
{}

bool SwapMemoryMapping::operator==(const SwapMemoryMapping &rhs) const {
  return page_map_level_4 == rhs.page_map_level_4 &&
         pml4i == rhs.pml4i &&
         pdpti == rhs.pdpti &&
         pdi == rhs.pdi &&
         pti == rhs.pti;
}
