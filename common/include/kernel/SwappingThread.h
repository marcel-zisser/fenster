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
    SwapMemoryMapping(size_t pid, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
    bool operator==(const SwapMemoryMapping &rhs) const;

    uint64 page_map_level_4;

    uint16 pml4i;
    uint16 pdpti;
    uint16 pdi;
    uint16 pti;
};

class SwappingThread : public Thread
{
  public:
      static SwappingThread *instance();

      void requestSwapOut(Condition &swapping_done);
      void requestSwapIn(size_t spn, size_t ppn, Condition &swapping_done);
      void insertIntoInvertedPageTable(size_t ppn, uint64 page_map_level_4, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
      void removeFromInvertedPageTable(size_t ppn, size_t page_map_level_4);
      void removeFromInvertedPageTable(size_t page_map_level_4);

      PageTableEntry resolveInverseMapping(SwapMemoryMapping mapping);

      //Getters
      Bitmap *getSwapUsageTable();
      Mutex &getIPTLock();
      Mutex &getSwappingLock();
      Condition &getSwappingActive();
      PageReplacementAlgorithm *getCurrentPra() const;

    private:
      SwappingThread();
      virtual ~SwappingThread();
      virtual void kill();
      virtual void Run();

      bool reserveSwapPages(uint32 spn, uint32 num);
      size_t allocSPN(size_t page_size = PAGE_SIZE);
      void freeSPN(uint32 swap_page_number, uint32 page_size = PAGE_SIZE);

      static SwappingThread *instance_;

      BDVirtualDevice* swapping_device_;
      size_t number_of_swap_pages_;
      ustl::list<SwapRequest> swap_request_list_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> swap_device_map_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> inverted_page_table;
      Bitmap* swap_usage_table_;
      size_t lowest_unreserved_swap_page_;
      PageReplacementAlgorithm* current_pra_;

      SpinLock lock_;
      Mutex ipt_lock_;
      Mutex swapping_lock_;
      Condition swapping_start_;
};