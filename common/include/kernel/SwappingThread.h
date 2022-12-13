//
// Created by nico on 01.12.22.
//
#pragma once

#include "Thread.h"
#include "BDManager.h"
#include "BDVirtualDevice.h"
#include "Bitmap.h"
#include "SpinLock.h"
#include "Mutex.h"
#include "Condition.h"
#include "PageReplacementAlgorithm.h"
#include "umap.h"
#include "ArchMemory.h"

class PageReplacementAlgorithm;

typedef struct {
    size_t spn;
    size_t ppn;
    Condition& swapping_done_;
} SwapRequest;

class SwapMemoryMapping
{
  public:
    SwapMemoryMapping(ArchMemory* arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
    bool operator==(const SwapMemoryMapping &rhs) const;

    ArchMemory* arch_mem_;

    uint16 pml4i_;
    uint16 pdpti_;
    uint16 pdi_;
    uint16 pti_;
};

class SwappingThread : public Thread
{
  public:
      static SwappingThread *instance();

      void requestSwapOut(Condition &swapping_done);
      void requestSwapIn(size_t spn, size_t ppn, Condition &swapping_done);
      void insertIntoInvertedPageTable(size_t ppn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
      void removeFromInvertedPageTable(size_t ppn, ArchMemory *arch_mem);
      size_t getRefCountFromIPT(size_t ppn);
      void insertIntoSwapDeviceMap(size_t spn, SwapMemoryMapping mapping);
      void insertIntoSwapDeviceMap(size_t spn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
      void removeFromSwapDeviceMap(size_t spn, ArchMemory *arch_mem);

      PageTableEntry* resolveInverseMapping(SwapMemoryMapping mapping);

      size_t allocSPN(size_t page_size = PAGE_SIZE);
      void freeSPN(uint32 swap_page_number, uint32 page_size = PAGE_SIZE);

      size_t incrementSwapRefCount(size_t index);
      size_t decreaseSwapRefCount(size_t index);

      //Getters
      Bitmap *getSwapUsageTable();
      ustl::list<uint16> &getSwapRefCounts();
      Mutex &getIPTLock();
      Mutex &getSwapDeviceMapLock();
      Mutex &getSwappingLock();
      Mutex &getSwapRefLock();
      Condition &getSwappingActive();
      PageReplacementAlgorithm *getCurrentPra() const;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>>& getInvertedPageTable();

    void printBitmap()
    {
      swap_usage_table_->bmprint();
    }

    private:
      SwappingThread();
      virtual ~SwappingThread();
      virtual void kill();
      virtual void Run();

      bool reserveSwapPages(uint32 spn, uint32 num);

      static SwappingThread *instance_;

      BDVirtualDevice* swapping_device_;
      size_t number_of_swap_pages_;
      ustl::list<SwapRequest> swap_request_list_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> swap_device_map_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> inverted_page_table;

      Bitmap* swap_usage_table_;
      ustl::list<uint16> swap_ref_counts_;
      size_t lowest_unreserved_swap_page_;
      PageReplacementAlgorithm* current_pra_;

      SpinLock swap_bitmap_lock_;
      Mutex ipt_lock_;
      Mutex swap_device_map_lock_;
      Mutex swapping_lock_;
      Mutex swap_ref_count_lock_;
      Condition swapping_start_;
};