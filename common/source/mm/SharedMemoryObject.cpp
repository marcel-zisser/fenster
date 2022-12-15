#include "SharedMemoryObject.h"
#include "ArchThreads.h"

SharedMemoryObject::SharedMemoryObject(const char* path) : path_(path), arch_memory_lock_("shared_memory_object::archmemory_lock"),
                                                           references_(0){
}


SharedMemoryObject::SharedMemoryObject(size_t pid) : path_(ustl::string()), pid_(pid), arch_memory_lock_("shared_memory_object::archmemory_lock"),
                                                           references_(0){
}

SharedMemoryObject::~SharedMemoryObject(){
  // assert(0);
  debug(SHARED_MEM, "destructing shm_obj");
}

Mutex &SharedMemoryObject::getArchMemoryLock(){
  return arch_memory_lock_;
}

size_t SharedMemoryObject::getReferenceCount(){
  return references_;
}

void SharedMemoryObject::increaseReferenceCount(){
  ArchThreads::atomic_add(references_, 1);
}
void SharedMemoryObject::decreaseReferenceCount(){
  ArchThreads::atomic_add(references_, -1);
}