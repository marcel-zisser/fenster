#include "SharedMemoryObject.h"
#include "PageManager.h"

SharedMemoryObject::SharedMemoryObject(ustl::string path, int oflag, size_t mode) : path_(path), oflag_(oflag), mode_(mode), 
                                                                                    references_lock_("shared_memory_object::references_lock_"){}

SharedMemoryObject::~SharedMemoryObject(){
  debug(SHARED_MEM, "destructing shm_obj\n");
}

size_t SharedMemoryObject::getReferenceCount(){
  return references_;
}

void SharedMemoryObject::increaseReferenceCount(){
  references_lock_.acquire();
  references_++;
  debug(SHARED_MEM, "updated ref count from %d to %d\n", references_-1, references_);
  references_lock_.release();
}
void SharedMemoryObject::decreaseReferenceCount(){
  references_lock_.acquire();
  references_--;
  if(references_ == 0){
    // ? D:
  }
  references_lock_.release();
}

Mutex &SharedMemoryObject::getReferencesLock(){
  return references_lock_;
}
