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
    virtual void ftruncate(size_t length);

    Mutex &getSharedPPNsLock();
    ustl::list<size_t> &getSharedPPNs();
    void setSharedPPNs(ustl::list<size_t> &ppns);
    void insertPPN(size_t ppn);

    
protected:

    size_t page_aligned_length_;

    Mutex shared_ppns_lock_;
    ustl::list<size_t> shared_ppns_;
}; 