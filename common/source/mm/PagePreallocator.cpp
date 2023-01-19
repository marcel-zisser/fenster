//
// Created by marcel on 16.01.23.
//

#include "PagePreallocator.h"
#include "PageManager.h"

PagePreallocator::PagePreallocator(int count):
  prealloced_ppn_list_lock_("PagePreallocator::prealloced_ppn_list_lock_") {

  ustl::list<size_t> temp_list;
  for(int i = 0; i < count; i++)
  {
    temp_list.push_front(PageManager::instance()->allocPPN());
  }

  prealloced_ppn_list_lock_.acquire();
  for(int i = 0; i < count; i++)
  {
    this->prealloced_ppn_list_.push_front(temp_list[i]);
  }
  prealloced_ppn_list_lock_.release();
}

PagePreallocator::~PagePreallocator() {
  prealloced_ppn_list_lock_.acquire();
  for(size_t ppn : prealloced_ppn_list_)
  {
    PageManager::instance()->freePPN(ppn);
  }
  prealloced_ppn_list_.clear();
  prealloced_ppn_list_lock_.release();
}

void PagePreallocator::addPages(int count) {
  ustl::list<size_t> temp_list;
  for(int i = 0; i < count; i++)
  {
    temp_list.push_back(PageManager::instance()->allocPPN());
  }

  prealloced_ppn_list_lock_.acquire();
  for(int i = 0; i < count; i++)
  {
    this->prealloced_ppn_list_.push_front(temp_list[i]);
  }
  prealloced_ppn_list_lock_.release();
}

size_t PagePreallocator::popPage() {
  prealloced_ppn_list_lock_.acquire();
  size_t retVal = prealloced_ppn_list_.front();
  prealloced_ppn_list_.pop_front();
  prealloced_ppn_list_lock_.release();
  return retVal;
}

size_t PagePreallocator::peekLastPage() {
  prealloced_ppn_list_lock_.acquire();
  size_t retVal = prealloced_ppn_list_.back();
  prealloced_ppn_list_lock_.release();
  return retVal;
}

size_t PagePreallocator::popLastPage() {
  prealloced_ppn_list_lock_.acquire();
  size_t retVal = prealloced_ppn_list_.back();
  prealloced_ppn_list_.pop_back();
  prealloced_ppn_list_lock_.release();
  return retVal;
}

void PagePreallocator::pushBack(size_t ppn) {
  prealloced_ppn_list_lock_.acquire();
  prealloced_ppn_list_.push_back(ppn);
  prealloced_ppn_list_lock_.release();
}

void PagePreallocator::freeAllPages() {
  prealloced_ppn_list_lock_.acquire();
  for(size_t ppn : prealloced_ppn_list_)
  {
    PageManager::instance()->freePPN(ppn);
  }
  prealloced_ppn_list_lock_.release();
}


