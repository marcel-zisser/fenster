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
    void setLength(size_t length);
    void ftruncate(size_t length);

    Mutex &getSharedPPNsLock();
    ustl::list<size_t> &getSharedPPNs();
    void setSharedPPNs(ustl::list<size_t> &ppns);

    static size_t id;
    const int currentID;
    
protected:
    void insertPPN(size_t ppn);

    size_t length_;

    Mutex shared_ppns_lock_;
    ustl::list<size_t> shared_ppns_;
}; 