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

class SwapMemoryMapping
{
  public:
    SwapMemoryMapping(size_t pid, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
    bool operator==(const SwapMemoryMapping &rhs) const;

    ArchMemory* a_mem;

    uint16 pml4i;
    uint16 pdpti;
    uint16 pdi;
    uint16 pti;
};

class SwappingThread : public Thread
{
public:
    static SwappingThread *instance();

    void requestPageSwap(size_t pid, size_t page);
    void insertPhysicalMemoryMapping(size_t ppn, size_t pid, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
    void removePhysicalMemoryMapping(size_t ppn, size_t pid);

    //Getters
    Bitmap *getSwapUsageTable();
    Mutex &getSwappingLock();
    Condition &getSwappingActive();
    Condition &getSwappingDone();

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
    ustl::list<ustl::pair<size_t, size_t>> swap_request_list_;
    ustl::map<size_t, ustl::list<SwapMemoryMapping>> swap_device_map_;
    ustl::map<size_t, ustl::list<SwapMemoryMapping>> physical_memory_map_;
    Bitmap* swap_usage_table_;
    size_t lowest_unreserved_swap_page_;
    PageReplacementAlgorithm* current_pra_;

    SpinLock lock_;
    Mutex swapping_lock_;
    Condition swapping_start_;
    Condition swapping_done_;
};