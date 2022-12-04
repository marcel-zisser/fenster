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

SwappingThread *SwappingThread::instance_ = nullptr;

SwappingThread::SwappingThread() :
        Thread(0, "SwappingThread", Thread::KERNEL_THREAD),
        swapping_lock_("SwappingThread::swapping_lock_"),
        swapping_start_(&swapping_lock_, "SwappingThread::swapping_start_"),
        swapping_done_(&swapping_lock_, "SwappingThread::swapping_done_")
{
  swapping_device_ = BDManager::getInstance()->getDeviceByNumber(3);
  swapping_device_->setBlockSize(PAGE_SIZE);

  swap_usage_table_ = new Bitmap(swapping_device_->getNumBlocks());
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
