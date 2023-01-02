#include "SharedMemoryObject.h"
#include "ArchThreads.h"
#include "PageManager.h"

SharedMemoryObject::SharedMemoryObject(const char* path) : path_(path), shared_ppns_lock_("shared_memory_object::shared_ppns_lock_"),
                                                           references_lock_("shared_memory_object::references_lock_"), has_no_references_(&references_lock_, "shared_memory_object::has_no_references_"),
                                                           references_(0), length_(0){
}


SharedMemoryObject::SharedMemoryObject(size_t pid) : path_(ustl::string()), pid_(pid), shared_ppns_lock_("shared_memory_object::shared_ppns_lock_"),
                                                           references_lock_("shared_memory_object::references_lock_"), has_no_references_(&references_lock_, "shared_memory_object::has_no_references_"),
                                                           references_(0), length_(0){
}

SharedMemoryObject::~SharedMemoryObject(){
  debug(SHARED_MEM, "destruct shm_obj '%s'\n", path_.c_str());
  
  for(auto ppn : shared_ppns_){
    debug(SHARED_MEM, "freeing shm ppn: %d\n", ppn);
  }

  for(auto ppn : shared_ppns_){
    PageManager::instance()->freePPN(ppn);
  }
}

Mutex &SharedMemoryObject::getSharedPPNsLock(){
  return shared_ppns_lock_;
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
    // has_no_references_.signal();
    debug(SHARED_MEM, "ref count is now zero\n");
    references_lock_.release();
    delete this;
  }
  references_lock_.release();
}

Mutex &SharedMemoryObject::getReferencesLock(){
  return references_lock_;
}
Condition &SharedMemoryObject::getHasNoReferencesCondition(){
  return has_no_references_;
}


void SharedMemoryObject::insertSharedPPN(size_t ppn){
  assert(shared_ppns_lock_.isHeldBy(currentThread));
  debug(SHARED_MEM, "SHM PPN's\n");
  for(auto ppn : shared_ppns_){
    debug(SHARED_MEM, "%d, ", ppn);
  }
  debug(SHARED_MEM, "inserting shm ppn %d\n", ppn);
    
  assert(ustl::find(shared_ppns_, ppn) == shared_ppns_.end() && "ppn was already in this list");
  shared_ppns_.push_back(ppn);
}

ustl::list<size_t> SharedMemoryObject::getSharedPPNs(){
  return shared_ppns_;
}


void SharedMemoryObject::setLength(size_t length){
  length_ = length;

  size_t pages_to_alloc = length / PAGE_SIZE;
  size_t remainder = length % PAGE_SIZE;
  
  pages_to_alloc += remainder != 0 ? 1 : 0;

  // TODO what happens when calling setLength / ftruncate for a second time?
  getSharedPPNsLock().acquire();
  for(size_t i = 0; i < pages_to_alloc; i++){
    insertSharedPPN(PageManager::instance()->allocPPN());
  }
  getSharedPPNsLock().release();

  debug(SHARED_MEM, "shm_obj '%s' changed length to %d, alloced %d pages\n", path_.c_str(), length_, pages_to_alloc);
}

size_t SharedMemoryObject::getLength(){
  return length_;
}