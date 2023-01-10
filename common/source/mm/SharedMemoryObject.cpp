#include "SharedMemoryObject.h"
#include "PageManager.h"
#include "Scheduler.h"
#include "Mutex.h"

size_t SharedMemoryObject::id;

SharedMemoryObject::SharedMemoryObject(ustl::string path, int oflag, size_t mode) : currentID(id++), path_(path), oflag_(oflag), mode_(mode), 
                                                                                    references_lock_("shared_memory_object::references_lock_"){}

SharedMemoryObject::SharedMemoryObject() : currentID(id++), references_lock_("shared_memory_object::references_lock_"),
                                           is_unlinked_(true){
    debug(SHARED_MEM, "created anonymous shm obj\n");
}
    

SharedMemoryObject::~SharedMemoryObject(){
  assert(is_unlinked_ && "you should not delete a shm_obj when it is not unlinked!");
  debug(SHARED_MEM, "destructing shm_obj\n");
  getSharedPPNsLock().acquire();
  debug(SHARED_MEM, "free all %d ppns\n", getSharedPPNs().size());
  for(auto ppn : getSharedPPNs()){
    if(ppn != (size_t)-1)
      PageManager::instance()->freePPN(ppn);
  }
  getSharedPPNsLock().release();
}

size_t SharedMemoryObject::getReferenceCount(){
  assert(references_lock_.isHeldBy(currentThread));
  debug(SHARED_MEM, "ref count is %d\n", references_);
  return references_;
}

void SharedMemoryObject::increaseReferenceCount(){
  assert(references_lock_.isHeldBy(currentThread));
  references_++;
  debug(SHARED_MEM, "updated ref count from %d to %d\n", references_ - 1, references_);
}
void SharedMemoryObject::decreaseReferenceCount(){
  assert(references_lock_.isHeldBy(currentThread));
  references_--;
  debug(SHARED_MEM, "updated ref count from %d to %d\n", references_ + 1, references_);

}

Mutex &SharedMemoryObject::getReferencesLock(){
  return references_lock_;
}

ustl::string SharedMemoryObject::getPath(){
  return path_;
}

bool SharedMemoryObject::isUnlinked(){
  return is_unlinked_;
}

void SharedMemoryObject::setUnlinked(bool unlinked){
  is_unlinked_ = unlinked;
}