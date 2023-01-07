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
  if(length_ == length)
    return;
  length_ = length;
  size_t pages_to_alloc = length / PAGE_SIZE;
  size_t remainder = length % PAGE_SIZE;
  
  pages_to_alloc += remainder != 0 ? 1 : 0;
  debug(SHARED_MEM, "%d\n", pages_to_alloc);

  ustl::list<size_t> ppns;

  size_t number_of_required_ppns = 0;
  size_t number_of_required_ppns_check = 0;
  do{
    getSharedPPNsLock().acquire();
    number_of_required_ppns = shared_ppns_.size();
    ustl::copy(shared_ppns_, ustl::back_inserter(ppns));
    assert(shared_ppns_ == ppns);
    getSharedPPNsLock().release();

    if(pages_to_alloc > number_of_required_ppns){
      debug(SHARED_MEM, "allocing %d pages\n", pages_to_alloc - number_of_required_ppns);
      for(size_t i = 0; i < pages_to_alloc - number_of_required_ppns; i++){
        ppns.push_back(PageManager::instance()->allocPPN());
      }
    } 

    getSharedPPNsLock().acquire();

    ustl::string ppn_str("ppn: ");
    ustl::string shm_str("shm: ");

    for(auto ppn : ppns)
      ppn_str.append(ustl::to_string(ppn) + " ");
    for(auto ppn : shared_ppns_)
      shm_str.append(ustl::to_string(ppn) + " ");

    debug(SHARED_MEM, "%s\n", ppn_str.c_str());
    debug(SHARED_MEM, "%s\n", shm_str.c_str());

    number_of_required_ppns_check = shared_ppns_.size();

    if(number_of_required_ppns >= number_of_required_ppns_check){
      for (size_t i = 0; i < number_of_required_ppns - number_of_required_ppns_check; i++){
        PageManager::instance()->freePPN(ppns.front());
        debug(SHARED_MEM, "freed: %d\n", ppns.front());
        ppns.pop_front();
      }

      number_of_required_ppns = number_of_required_ppns_check;
    } else {
      // for(auto ppn : ppns)
      for(size_t i = getSharedPPNs().size(); i < ppns.size(); i++){
        PageManager::instance()->freePPN(ppns.at(i));
        debug(SHARED_MEM, "freedx %d\n", ppns.at(i));
      }

      ppns.clear();
      getSharedPPNsLock().release();
      debug(SHARED_MEM, "SCHEIsE\n");
    }
  }
  while(number_of_required_ppns != number_of_required_ppns_check);

  // pages_to_alloc = ppns.size();
  debug(SHARED_MEM, "truncate alloc %ld\tshared %ld\tppns %ld\n", pages_to_alloc, shared_ppns_.size(), ppns.size());

  if(shared_ppns_.size() == 0){
    // TODO what happens when calling setLength / ftruncate for a second time?
    for(size_t i = 0; i < pages_to_alloc; i++){
      size_t ppn = ppns.at(i);
      insertPPN(ppn);
    }

    debug(SHARED_MEM, "Memory obj changed length to %d, alloced %d pages\n", length_, pages_to_alloc);
    // debug(SHARED_MEM, "shm_obj '%s' changed length to %d, alloced %d pages\n", path_.c_str(), length_, pages_to_alloc);
  } else if(pages_to_alloc < shared_ppns_.size()){
    for(size_t i = pages_to_alloc; i < shared_ppns_.size(); i++){
      size_t ppn = shared_ppns_.at(i);
      PageManager::instance()->freePPN(ppn);
    }

    debug(SHARED_MEM, "truncate: freed %d ppns\n", shared_ppns_.size() - pages_to_alloc);
    shared_ppns_.erase(shared_ppns_.begin() + pages_to_alloc, shared_ppns_.end());

  } else if(pages_to_alloc > shared_ppns_.size()){
    debug(SHARED_MEM, "truncate: added %d ppns\n", pages_to_alloc - shared_ppns_.size());

    for(size_t i = shared_ppns_.size(); i < pages_to_alloc; i++){
      size_t ppn = ppns.at(i);
      debug(SHARED_MEM, "%d\n", ppn);
      insertPPN(ppn);
    } 
  } 
  // assert(pages_to_alloc != shared_ppns_.size());
  getSharedPPNsLock().release();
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
  assert(shared_ppns_lock_.isHeldBy(currentThread));    
  assert(ustl::find(shared_ppns_, ppn) == shared_ppns_.end() && "ppn was already in this list");
  shared_ppns_.push_back(ppn);
}


