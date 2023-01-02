#pragma once

#include "SharedMemoryObject.h"
#include "ustl/umap.h"
#include "Scheduler.h"


class SharedMemoryManager{
public:
    static const size_t PROT_NONE =     0x00000000;  // 00..00
    static const size_t PROT_READ =     0x00000001;  // ..0001
    static const size_t PROT_WRITE =    0x00000002;  // ..0010
    static const size_t PROT_EXEC =     0x00000004;  // ..0100

    static const size_t MAP_PRIVATE =   0x20000000;  // 0010..
    static const size_t MAP_SHARED =    0x40000000;  // 0100..
    static const size_t MAP_ANONYMOUS = 0x80000000;  // 1000..

    static SharedMemoryManager* instance();

    SharedMemoryManager();

    void insertShmObject(ustl::string path, SharedMemoryObject*);
    void insertShmObject(size_t pid, SharedMemoryObject*);

    ustl::map<ustl::string, SharedMemoryObject*> &getShmMap();
    ustl::map<size_t, SharedMemoryObject*> &getShmMapAnonymous();
    Mutex &getShmMapLock();
    Mutex &getShmMapAnonymousLock();
    
    bool exists(ustl::string path);

    void removeShmObj(ustl::string shm_obj);

private:
    static SharedMemoryManager* instance_;
    ustl::map<ustl::string, SharedMemoryObject*> shm_map_;
    ustl::map<size_t , SharedMemoryObject*> shm_map_anonymous_;

    Mutex shm_map_lock_;
    Mutex shm_map_anonymous_lock_;
};