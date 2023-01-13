#include "MemoryObject.h"
#include "PageManager.h"
#include "debug.h"
#include "assert.h"
#include "Scheduler.h"
#include "UserThread.h"
#include "Loader.h"
#include "UserProcess.h"

MemoryObject::MemoryObject() : shared_ppns_lock_("MemoryObject::shared_ppns_lock_"){
  debug(SHARED_MEM, "created mem_obj\n");
}

MemoryObject::MemoryObject(const MemoryObject &mem_obj) : page_aligned_length_(mem_obj.page_aligned_length_), 
                                                          shared_ppns_lock_(mem_obj.shared_ppns_lock_.getName()), 
                                                          shared_ppns_(mem_obj.shared_ppns_){

}

MemoryObject::~MemoryObject(){
  debug(SHARED_MEM, "destructing memory object\n");
//   debug(SHARED_MEM, "free all %d ppns\n", getSharedPPNs().size());
//   for(auto ppn : getSharedPPNs()){
//     PageManager::instance()->freePPN(ppn);
//   }
}

size_t MemoryObject::getLength(){
  return page_aligned_length_;
}

void MemoryObject::setLength(size_t length){
  page_aligned_length_ = length;
}

void MemoryObject::ftruncate(size_t length){
  debug(SHARED_MEM, "ftruncate in memo\n");
  page_aligned_length_ = length;
  
  page_aligned_length_ = length;

  size_t pages_to_alloc = length / PAGE_SIZE;
  size_t remainder = length % PAGE_SIZE;
  
  pages_to_alloc += remainder != 0 ? 1 : 0;
  getSharedPPNsLock().acquire();
  // TODO: second time ftruncate
  for(size_t i = 0; i < pages_to_alloc; i++){
    insertPPN(-1);
  }
  getSharedPPNsLock().release();

}

Mutex &MemoryObject::getSharedPPNsLock(){
  return shared_ppns_lock_;
}

ustl::list<size_t> &MemoryObject::getSharedPPNs(){
  assert(shared_ppns_lock_.isHeldBy(currentThread));    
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
  assert(shared_ppns_lock_.isHeldBy(currentThread));  
  if(ppn != (size_t)-1)  
    assert(ustl::find(shared_ppns_, ppn) == shared_ppns_.end() && "ppn was already in this list");
  shared_ppns_.push_back(ppn);
}


