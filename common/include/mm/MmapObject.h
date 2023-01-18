#pragma once

#include "MemoryObject.h"
#include "SharedMemoryObject.h"
#include "ustl/ulist.h"
#include "ustl/umap.h"
#include "Mutex.h"
#include "FileDescriptor.h"
#include "ArchMemory.h"
#include "DescriptorDecryptor.h"

class SharedMemoryObject;
class ArchMemory;   

class MmapObject : public MemoryObject{
public:
    static const size_t PROT_NONE =     0x00000000;  // 00..00
    static const size_t PROT_READ =     0x00000001;  // ..0001
    static const size_t PROT_WRITE =    0x00000002;  // ..0010
    static const size_t PROT_EXEC =     0x00000004;  // ..0100

    static const size_t MAP_PRIVATE =   0x20000000;  // 0010..
    static const size_t MAP_SHARED =    0x40000000;  // 0100..
    static const size_t MAP_ANONYMOUS = 0x80000000;  // 1000..

    MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset);
    MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset, SharedMemoryObject* shm_obj, DescriptorDecryptor* decriptor);
    MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset, FileDescriptor* file_obj, DescriptorDecryptor* decriptor);
    MmapObject(MmapObject &mmap_obj);
    ~MmapObject();

    size_t getStartAddress();
    size_t getEndAddress();
    void setStartAddress(size_t addr);
    void setEndAddress(size_t addr);
    void setLength(size_t len);

    int getProt();
    int getFlags();
    size_t getRealLength();
    size_t getOffset();

    SharedMemoryObject* getShmObj();
    FileDescriptor* getFileObj();
    DescriptorDecryptor* getDescriptor();

    bool isMapped();
    void setMapped(bool mapped);

    ustl::map<size_t, size_t> &getPageMap();
    ustl::list<size_t> &getPPNsToFree();
    void insertPPNToFree(size_t ppn);

    Mutex &getPageMapLock();

    ArchMemory* arch_mem_;

    void writeToFile(size_t offset, size_t length);

private:
    MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset, SharedMemoryObject* shm_obj, FileDescriptor* file_obj, DescriptorDecryptor* decriptor);
    size_t addr_start_;
    int prot_;
    int flags_;
    int fd_;
    size_t offset_;
    SharedMemoryObject* shm_obj_;
    FileDescriptor* file_obj_;

    size_t addr_end_;
    size_t real_length_;

    size_t mapped_ = 1;

    ustl::list<size_t> ppns_to_free_;

    ustl::map<size_t, size_t> page_map_;
    Mutex page_map_lock_;

    DescriptorDecryptor* descriptor_;
};