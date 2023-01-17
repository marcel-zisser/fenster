//
// Created by marcel on 16.01.23.
//

#ifndef SWEB_PAGEPREALLOCATOR_H
#define SWEB_PAGEPREALLOCATOR_H

#include "types.h"
#include "ulist.h"
#include "Mutex.h"

class PagePreallocator
{
  public:
    PagePreallocator(int count);
    virtual ~PagePreallocator();

    void addPages(int count);
    size_t popPage();
    size_t peekLastPage();
    size_t popLastPage();
    void pushBack(size_t ppn);
    void freeAllPages();

  private:
    ustl::list<size_t> prealloced_ppn_list_;
    Mutex prealloced_ppn_list_lock_;

};
#endif //SWEB_PAGEPREALLOCATOR_H
