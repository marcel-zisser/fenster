#pragma once

#include "types.h"
#include "Bitmap.h"
#include "SpinLock.h"
#include "paging-definitions.h"

class SwapPageManager
{
  public:
    static SwapPageManager *instance();

    /**
     * returns the number of 4k Pages avaible to sweb.
     * ((size of the first usable memory region or max 1Gb) / PAGESIZE)
     * @return number of available pages
     */
    uint32 getTotalNumPages() const;

    /**
     * returns the number of currently free pages
     * @return number of free pages
     */
    size_t getNumFreePages() const;

    /**
     * returns the number of the lowest free Page
     * and marks that Page as used.
     * returns always 4kb ppns!
     */
    uint32 allocSPN(size_t page_size = PAGE_SIZE);

    /**
     * marks physical page <swap_page_number> as free, if it was used in
     * user or kernel space.
     * @param swap_page_number Physcial Page to mark as unused
     */
    void freeSPN(uint32 swap_page_number, uint32 page_size = PAGE_SIZE);

    Thread* heldBy()
    {
      return lock_.heldBy();
    }

    SwapPageManager();

    void printBitmap()
    {
      swap_usage_table_->bmprint();
    }


  private:
    /**
     * used internally to mark pages as reserved
     * @param ppn
     * @param num
     * @return
     */
    bool reserveSwapPages(uint32 spn, uint32 num = 1);

    SwapPageManager(SwapPageManager const&);

    Bitmap* swap_usage_table_;
    uint32 number_of_swap_pages_;
    uint32 lowest_unreserved_swap_page_;

    SpinLock lock_;

    static SwapPageManager* instance_;
};
