#pragma once

#include "MemoryObject.h"
#include "ustl/ustring.h"

class SharedMemoryObject : public MemoryObject{
public:
    static const size_t PROT_NONE =     0x00000000;  // 00..00
    static const size_t PROT_READ =     0x00000001;  // ..0001
    static const size_t PROT_WRITE =    0x00000002;  // ..0010
    static const size_t PROT_EXEC =     0x00000004;  // ..0100

    static const size_t MAP_PRIVATE =   0x20000000;  // 0010..
    static const size_t MAP_SHARED =    0x40000000;  // 0100..
    static const size_t MAP_ANONYMOUS = 0x80000000;  // 1000..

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