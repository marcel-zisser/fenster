#include "MemoryObject.h"
#include "PageManager.h"
#include "debug.h"
#include "assert.h"
#include "Scheduler.h"

MemoryObject::MemoryObject() : shared_ppns_lock_("MemoryObject::shared_ppns_lock_"){}

size_t MemoryObject::getLength(){
    return length_;
}

void MemoryObject::setLength(size_t length){
 length_ = length;

  size_t pages_to_alloc = length / PAGE_SIZE;
  size_t remainder = length % PAGE_SIZE;
  
  pages_to_alloc += remainder != 0 ? 1 : 0;

  // TODO what happens when calling setLength / ftruncate for a second time?
  getSharedPPNsLock().acquire();
  for(size_t i = 0; i < pages_to_alloc; i++){
    insertPPN(PageManager::instance()->allocPPN());
  }
  getSharedPPNsLock().release();

//   debug(SHARED_MEM, "shm_obj '%s' changed length to %d, alloced %d pages\n", path_.c_str(), length_, pages_to_alloc);
}

Mutex &MemoryObject::getSharedPPNsLock(){
  return shared_ppns_lock_;
}

ustl::list<size_t> &MemoryObject::getSharedPPNs(){
  return shared_ppns_;
}

void MemoryObject::insertPPN(size_t ppn){
  assert(shared_ppns_lock_.isHeldBy(currentThread));
  debug(SHARED_MEM, "SHM PPN's\n");
  for(auto ppn : shared_ppns_){
    debug(SHARED_MEM, "%d, ", ppn);
  }
  debug(SHARED_MEM, "inserting shm ppn %d\n", ppn);
    
  assert(ustl::find(shared_ppns_, ppn) == shared_ppns_.end() && "ppn was already in this list");
  shared_ppns_.push_back(ppn);
}


