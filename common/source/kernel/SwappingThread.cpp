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
        swapping_lock_("SwappingThread::swapping_lock_"),
        swapping_start_(&swapping_lock_, "SwappingThread::swapping_start_"),
        swapping_done_(&swapping_lock_, "SwappingThread::swapping_done_")
{
  swapping_device_ = BDManager::getInstance()->getDeviceByNumber(3);
  swapping_device_->setBlockSize(PAGE_SIZE);

  number_of_swap_pages_ = swapping_device_->getNumBlocks();
  swap_usage_table_ = new Bitmap(number_of_swap_pages_);
  lowest_unreserved_swap_page_ = 0;
  current_pra_ = new RandomPRA();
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
      size_t page_to_evict = current_pra_->findPageToEvict();

      if (request.first == -1ULL && request.second == -1ULL)
      {
        debug(SWAPPING_THREAD, "Found request to evict page: %ld.\n", page_to_evict);
      }

    }

    swap_request_list_.clear();
    swapping_done_.broadcast();

    Scheduler::instance()->yield();
  }
}

void SwappingThread::requestPageSwap(size_t pid, size_t page) {
  swap_request_list_.push_back(ustl::pair<size_t, size_t>(pid, page));
}

Bitmap *SwappingThread::getSwapUsageTable() {
  return swap_usage_table_;
}

Mutex &SwappingThread::getSwappingLock() {
  return swapping_lock_;
}

Condition &SwappingThread::getSwappingActive() {
  return swapping_start_;
}

Condition &SwappingThread::getSwappingDone() {
  return swapping_done_;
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
