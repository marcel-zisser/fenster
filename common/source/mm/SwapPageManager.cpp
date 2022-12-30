#include "SwapPageManager.h"
#include "ArchMemory.h"
#include "Scheduler.h"
#include "OOMKiller.h"
#include "UserThread.h"
#include "UserProcess.h"

SwapPageManager spm;
SwapPageManager* SwapPageManager::instance_ = nullptr;

SwapPageManager* SwapPageManager::instance()
{
  if (unlikely(!instance_))
    new (&spm) SwapPageManager();
  return instance_;
}

SwapPageManager::SwapPageManager() :
        lock_("SwapPageManager::lock_")
{
  assert(instance_ == nullptr);
  instance_ = this;
  number_of_swap_pages_ = 0;
  lowest_unreserved_swap_page_ = 0;

  number_of_swap_pages_ = SwappingThread::instance()->getSwappingDevice()->getNumBlocks();
  swap_usage_table_ = new Bitmap(number_of_swap_pages_);

  debug(PM, "Ctor: find lowest unreserved page\n");
  for (size_t p = 0; p < number_of_swap_pages_; ++p)
  {
    if (!swap_usage_table_->getBit(p))
    {
      lowest_unreserved_swap_page_ = p;
      break;
    }
  }

  assert(lowest_unreserved_swap_page_ < number_of_swap_pages_);

}

uint32 SwapPageManager::getTotalNumPages() const
{
  return number_of_swap_pages_;
}

size_t SwapPageManager::getNumFreePages() const
{
  return swap_usage_table_->getNumFreeBits();
}

bool SwapPageManager::reserveSwapPages(uint32 spn, uint32 num)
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

uint32 SwapPageManager::allocSPN(size_t page_size)
{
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
      assert(false && "Ran out of Swap Pages!");
//      TODO: Implement OOMKiller
//      OOMKiller::instance()->getOomKillerLock().acquire();
//      OOMKiller::instance()->getOomKillerStart().signal();
//      OOMKiller::instance()->getOomKillerDone().waitAndRelease();
    }

  } while (found == 0);

  return found;
}

void SwapPageManager::freeSPN(uint32 swap_page_number, uint32 page_size)
{
  assert((page_size % PAGE_SIZE) == 0);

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
