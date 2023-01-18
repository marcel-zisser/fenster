#pragma once

#include "types.h"
#include "Mutex.h"
#include "ustl/ulist.h"

class MemoryObject{
public:
    MemoryObject();
    MemoryObject(const MemoryObject &mem_obj);
    virtual ~MemoryObject() = 0;

    size_t getLength();
    virtual void setLength(size_t length);

protected:

    size_t page_aligned_length_;

}; 