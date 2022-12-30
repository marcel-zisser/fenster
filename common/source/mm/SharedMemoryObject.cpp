#include "SharedMemoryObject.h"
#include "ArchThreads.h"
#include "PageManager.h"

SharedMemoryObject::SharedMemoryObject(const char* path) : path_(path), shared_ppns_lock_("shared_memory_object::shared_ppns_lock_"),
                                                           references_(0), length_(0){
}


SharedMemoryObject::SharedMemoryObject(size_t pid) : path_(ustl::string()), pid_(pid), shared_ppns_lock_("shared_memory_object::shared_ppns_lock_"),
                                                           references_(0), length_(0){
}

SharedMemoryObject::~SharedMemoryObject(){
  debug(SHARED_MEM, "destroy shm_obj '%s'\n", path_.c_str());
}

Mutex &SharedMemoryObject::getSharedPPNsLock(){
  return shared_ppns_lock_;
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

void SharedMemoryObject::insertSharedPPN(size_t ppn){
  assert(shared_ppns_lock_.isHeldBy(currentThread));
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