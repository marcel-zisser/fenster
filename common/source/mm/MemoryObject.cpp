#include "MemoryObject.h"
#include "PageManager.h"
#include "debug.h"
#include "assert.h"
#include "Scheduler.h"
#include "UserThread.h"
#include "Loader.h"

size_t MemoryObject::id;

MemoryObject::MemoryObject() : currentID(MemoryObject::id++), shared_ppns_lock_("MemoryObject::shared_ppns_lock_"){
  debug(SHARED_MEM, "created mem_obj id: %d\n", currentID);
}

MemoryObject::MemoryObject(const MemoryObject &mem_obj) : currentID(mem_obj.currentID + 1),
           length_(mem_obj.length_), shared_ppns_lock_(mem_obj.shared_ppns_lock_.getName()), shared_ppns_(mem_obj.shared_ppns_){

}

MemoryObject::~MemoryObject(){
  debug(SHARED_MEM, "destructing memory object\n");
//   debug(SHARED_MEM, "free all %d ppns\n", getSharedPPNs().size());
//   for(auto ppn : getSharedPPNs()){
//     PageManager::instance()->freePPN(ppn);
//   }
}

size_t MemoryObject::getLength(){
  return length_;
}

void MemoryObject::setLength(size_t length){
  length_ = length;
}

void MemoryObject::ftruncate(size_t length){
  length_ = length;
  size_t pages_to_alloc = length / PAGE_SIZE;
  size_t remainder = length % PAGE_SIZE;
  
  pages_to_alloc += remainder != 0 ? 1 : 0;
  for(size_t i = 0; i < pages_to_alloc; i++){
      getSharedPPNsLock().acquire();
      insertPPN(-1);
      getSharedPPNsLock().release();
  }


  // if(shared_ppns_.size() == 0){
  //   // TODO what happens when calling setLength / ftruncate for a second time?
  //   for(size_t i = 0; i < pages_to_alloc; i++){
  //     size_t ppn = PageManager::instance()->allocPPN();
  //     getSharedPPNsLock().acquire();
  //     insertPPN(ppn);
  //     getSharedPPNsLock().release();
  //   }

  //   debug(SHARED_MEM, "Memory obj changed length to %d, alloced %d pages\n", length_, pages_to_alloc);
  //   // debug(SHARED_MEM, "shm_obj '%s' changed length to %d, alloced %d pages\n", path_.c_str(), length_, pages_to_alloc);
  // } else if(pages_to_alloc < shared_ppns_.size()){
  //   for(size_t i = pages_to_alloc; i < shared_ppns_.size(); i++){
  //     size_t ppn = shared_ppns_.at(i);
  //     PageManager::instance()->freePPN(ppn);
  //   }

  //   debug(SHARED_MEM, "truncate: freed %d ppns\n", shared_ppns_.size() - pages_to_alloc);
  //   shared_ppns_.erase(shared_ppns_.begin() + pages_to_alloc, shared_ppns_.end());

  // } else if(pages_to_alloc > shared_ppns_.size()){
  //   debug(SHARED_MEM, "truncate: added %d ppns\n", pages_to_alloc - shared_ppns_.size());
  //   for(size_t i = shared_ppns_.size(); i < pages_to_alloc; i++){
  //     size_t ppn = PageManager::instance()->allocPPN();
  //     getSharedPPNsLock().acquire();
  //     insertPPN(ppn);
  //     getSharedPPNsLock().release();
  //   }

  // }
}

Mutex &MemoryObject::getSharedPPNsLock(){
  return shared_ppns_lock_;
}

ustl::list<size_t> &MemoryObject::getSharedPPNs(){
  // assert(shared_ppns_lock_.isHeldBy(currentThread));    
  return shared_ppns_;
}

void MemoryObject::setSharedPPNs(ustl::list<size_t> &ppns){
  assert(shared_ppns_lock_.isHeldBy(currentThread));
  debug(SHARED_MEM, "before set size: %d\n", shared_ppns_.size());
  shared_ppns_.clear();
  for(auto ppn : ppns){
    shared_ppns_.push_back(ppn);
  }
  debug(SHARED_MEM, "after set size: %d\n", shared_ppns_.size());

}

void MemoryObject::insertPPN(size_t ppn){
  // assert(shared_ppns_lock_.isHeldBy(currentThread));  
  if(ppn != (size_t)-1)  
    assert(ustl::find(shared_ppns_, ppn) == shared_ppns_.end() && "ppn was already in this list");
  shared_ppns_.push_back(ppn);
}


