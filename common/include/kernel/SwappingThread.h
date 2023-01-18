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
#include "SharedMemoryObject.h"

class SharedMemoryObject;
class PageReplacementAlgorithm;

typedef struct {
    size_t spn;
    size_t ppn;
    uint32* return_ppn;

    Condition& swapping_done_;
    Mutex& local_swapping_lock_;
} SwapRequest;

class SwapMemoryMapping
{
  public:
    SwapMemoryMapping(ArchMemory* arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
    SwapMemoryMapping(ArchMemory* arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti, SharedMemoryObject* shm_obj, size_t index);
    SwapMemoryMapping(){}
    bool operator==(const SwapMemoryMapping &rhs) const;

    ArchMemory* arch_mem_;

    uint16 pml4i_;
    uint16 pdpti_;
    uint16 pdi_;
    uint16 pti_;

    SharedMemoryObject* shm_obj_;
    size_t shm_index_;
};

class PRAMetaData
{
  public:
    // PRAMetaData(SwapMemoryMapping mapping, size_t age) : mapping_(mapping), age_(age){}
    // SwapMemoryMapping mapping_;
    PRAMetaData(size_t age, bool in_page_table) : age_(age), in_page_table_(in_page_table){}
    PRAMetaData() : age_(0), in_page_table_(false){}
    size_t age_;
    bool in_page_table_;
};

class SwappingThread : public Thread
{
  public:
      static SwappingThread *instance();

      void requestSwapOut(uint32* return_ppn, Condition &swapping_done, Mutex &local_swapping_lock);
      void requestSwapIn(size_t spn, size_t ppn, Condition &swapping_done, Mutex &local_swapping_lock);
      void insertIntoInvertedPageTable(size_t ppn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti, SharedMemoryObject* shm_obj = nullptr, size_t shm_index = -1);
      void insertIntoInvertedPageTable(size_t ppn, SwapMemoryMapping mapping);
      void removeFromInvertedPageTable(size_t ppn, ArchMemory *arch_mem);
      void removeFromInvertedPageTable(size_t ppn, SharedMemoryObject* shm_obj);
      void eraseAndFreeFromIPT(size_t ppn, bool shared = false);
      size_t getRefCountFromIPT(size_t ppn);
      void insertIntoSwapDeviceMap(size_t spn, SwapMemoryMapping mapping);
      void insertIntoSwapDeviceMap(size_t spn, ArchMemory *arch_mem, uint16 pml4i, uint16 pdpti, uint16 pdi, uint16 pti);
      void removeFromSwapDeviceMap(size_t spn, ArchMemory *arch_mem);
      void removeFromSwapDeviceMap(size_t spn, SharedMemoryObject *shm_obj);

      PageTableEntry* resolveInverseMapping(SwapMemoryMapping mapping);

      size_t allocSPN(size_t page_size = PAGE_SIZE);
      void freeSPN(uint32 swap_page_number, uint32 page_size = PAGE_SIZE);
      //Getters
      Bitmap *getSwapUsageTable();
      Mutex &getIPTLock();
      Mutex &getSwapDeviceMapLock();
      Mutex &getSwappingLock();
      Condition &getSwappingActive();
      PageReplacementAlgorithm *getCurrentPra() const;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>>& getInvertedPageTable();
      ustl::map<size_t, ustl::list<SwapMemoryMapping>>* getInvertedPageTablePointer();
      PRAMetaData *getPRAMetaData();
      ustl::map<size_t, ustl::list<SwapMemoryMapping>>& getSwapDeviceMap();

      static size_t SWAP_OUTS;
      static size_t SWAP_INS;
      void resetSwapStats();
      void swapPRA();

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
      void copyInvertedPageTable();


      static SwappingThread *instance_;

      BDVirtualDevice* swapping_device_;
      size_t number_of_swap_pages_;
      ustl::list<SwapRequest> swap_request_list_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> swap_device_map_;
      ustl::map<size_t, ustl::list<SwapMemoryMapping>> inverted_page_table;
      PRAMetaData inverted_page_table_copy_[2016];

      Bitmap* swap_usage_table_;
      size_t lowest_unreserved_swap_page_;
      PageReplacementAlgorithm* current_pra_;

      SpinLock swap_bitmap_lock_;
      Mutex ipt_lock_;
      Mutex swap_device_map_lock_;
      Mutex swapping_lock_;
      Condition swapping_start_;



};