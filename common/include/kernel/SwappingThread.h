//
// Created by nico on 01.12.22.
//
#pragma once

#include "Thread.h"
#include "BDManager.h"
#include "BDVirtualDevice.h"
#include "Bitmap.h"
#include "Condition.h"
#include "Mutex.h"
#include "PageReplacementAlgorithm.h"
#include "umap.h"

class PageReplacementAlgorithm;

class SwappingThread : public Thread
{
public:

    static SwappingThread *instance();

    void requestPageSwap(size_t pid, size_t page);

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

    static SwappingThread *instance_;

    BDVirtualDevice* swapping_device_;
    ustl::list<ustl::pair<size_t, size_t>> swap_request_list_;
    ustl::map<size_t, size_t> disk_map_;
    Bitmap* swap_usage_table_;
    PageReplacementAlgorithm* current_pra_;

    Mutex swapping_lock_;
    Condition swapping_start_;

    Condition swapping_done_;
};