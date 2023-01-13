#pragma once

#include "MemoryObject.h"
#include "ustl/ustring.h"
#include "MmapObject.h"
#include "ustl/ulist.h"

class MmapObject;

class SharedMemoryObject : public MemoryObject{
public:
    SharedMemoryObject(ustl::string path, int oflag, size_t mode);
    SharedMemoryObject();
    ~SharedMemoryObject();

    void increaseReferenceCount();
    size_t getReferenceCount();
    void decreaseReferenceCount();
    Mutex &getReferencesLock();

    bool isUnlinked();
    void setUnlinked(bool unlinked);

    ustl::string getPath();
    size_t getID() { return currentID; }

    void ftruncate(size_t length);

    Mutex &getMmapObjsLock();
    ustl::list<MmapObject*> &getMmapObjs();
    // bool isIndexAlloced(size_t index)


    static size_t id;

private:
    const int currentID;
    ustl::string path_;

    // TODO: do I really need those 2 here??? because these are process specific variables?
    int oflag_;
    size_t mode_;

    Mutex references_lock_;
    size_t references_; 

    bool is_unlinked_ = 0;

    Mutex mmap_objs_lock;
    ustl::list<MmapObject*> mmap_objs;
};