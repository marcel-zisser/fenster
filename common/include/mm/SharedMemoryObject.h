#pragma once

#include "MemoryObject.h"
#include "ustl/ustring.h"
#include "MmapObject.h"
#include "ustl/ulist.h"
#include "ArchMemory.h"

class MmapObject;

class SharedPPN{
public:
    SharedPPN(size_t ppn, size_t spn, size_t index, bool swapped, bool present)
             : ppn_(ppn), spn_(spn), index_(index), swapped_(swapped), present_(present){}

    bool operator==(const SharedPPN &rhs) const;
    SharedPPN &operator=(const SharedPPN &rhs);
    SharedPPN(const SharedPPN &ppn);

    ustl::list<ArchMemory*> arch_memories_;

    size_t ppn_;
    size_t spn_;
    size_t index_;
    bool swapped_;
    bool present_;
};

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


    Mutex &getSharedPPNsLock();
    ustl::list<SharedPPN> &getSharedPPNs();
    void insertPPN(SharedPPN ppn);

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

        
    Mutex shared_ppns_lock_;
    ustl::list<SharedPPN> shared_ppns_;
};