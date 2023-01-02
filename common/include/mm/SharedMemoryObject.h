#pragma once

#include "MemoryObject.h"
#include "ustl/ustring.h"

class SharedMemoryObject : public MemoryObject{
public:
    SharedMemoryObject(ustl::string path, int oflag, size_t mode);
    ~SharedMemoryObject();

    void increaseReferenceCount();
    size_t getReferenceCount();
    void decreaseReferenceCount();
    Mutex &getReferencesLock();


private:
    ustl::string path_;
    int oflag_;
    size_t mode_;

    Mutex references_lock_;
    size_t references_; 

};