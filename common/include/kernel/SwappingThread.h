//
// Created by nico on 01.12.22.
//
#pragma once

#include "Thread.h"
#include "BDManager.h"
#include "BDVirtualDevice.h"



class SwappingThread : public Thread
{
public:
    SwappingThread();
    virtual ~SwappingThread();
    virtual void kill();
    virtual void Run();

    BDVirtualDevice* swapping_device_;
};