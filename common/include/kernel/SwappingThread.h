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
    Mutex& local_swapping_lock_;
    uint32* ppn_ptr;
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

      void requestSwapOut(Condition &swapping_done, Mutex &local_swapping_lock, uint32* ppn_ptr);
      void requestSwapIn(size_t spn, size_t ppn, Condition &swapping_done, Mutex &local_swapping_lock);
      void insertIntoInvertedPageTable(size_t ppn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
      void insertIntoInvertedPageTable(size_t ppn, SwapMemoryMapping mapping);
      void removeFromInvertedPageTable(size_t ppn, ArchMemory *arch_mem);
      void eraseAndFreeFromIPT(size_t ppn);
      size_t getRefCountFromIPT(size_t ppn);
      void insertIntoSwapDeviceMap(size_t spn, SwapMemoryMapping mapping);
      void insertIntoSwapDeviceMap(size_t spn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
      void removeFromSwapDeviceMap(size_t spn, ArchMemory *arch_mem);

      PageTableEntry* resolveInverseMapping(SwapMemoryMapping mapping);

      //Getters
      BDVirtualDevice *getSwappingDevice() const;

      Mutex &getIPTLock();
      Mutex &getSwapDeviceMapLock();
      Mutex &getSwappingLock();
      Condition &getSwappingActive();
      PageReplacementAlgorithm *getCurrentPra() const;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>>& getInvertedPageTable();
      ustl::map<size_t, ustl::list<SwapMemoryMapping>>& getSwapDeviceMap();

    private:
      SwappingThread();
      virtual ~SwappingThread();
      virtual void kill();
      virtual void Run();

      static SwappingThread *instance_;

      BDVirtualDevice* swapping_device_;
      ustl::list<SwapRequest> swap_request_list_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> swap_device_map_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> inverted_page_table;

      PageReplacementAlgorithm* current_pra_;

      Mutex ipt_lock_;
      Mutex swap_device_map_lock_;
      Mutex swapping_lock_;
      Condition swapping_start_;
};