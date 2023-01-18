#include "SharedMemoryObject.h"
#include "PageManager.h"
#include "Scheduler.h"
#include "Mutex.h"
#include "ArchMemory.h"

size_t SharedMemoryObject::id;

SharedMemoryObject::SharedMemoryObject(ustl::string path, int oflag, size_t mode) : currentID(id++), path_(path), oflag_(oflag), mode_(mode), 
                                                                                    references_lock_("shared_memory_object::references_lock_"), 
                                                                                    mmap_objs_lock("shared_memory_object::mmap_objs_lock"), 
                                                                                    shared_ppns_lock_("shared_memory_object::shared_ppns_lock_") {}

// TODO: is this even used anywhere?
SharedMemoryObject::SharedMemoryObject() : currentID(id++), references_lock_("shared_memory_object::references_lock_"),
                                           is_unlinked_(true), mmap_objs_lock("shared_memory_object::mmap_objs_lock"),
                                           shared_ppns_lock_("shared_memory_object::shared_ppns_lock_") {
    debug(SHARED_MEM, "created anonymous shm obj\n");
}
    

SharedMemoryObject::~SharedMemoryObject(){
  assert(is_unlinked_ && "you should not delete a shm_obj when it is not unlinked!");
  debug(SHARED_MEM, "destructing shm_obj\n");
  getSharedPPNsLock().acquire();
  debug(SHARED_MEM, "free all %d ppns\n", getSharedPPNs().size());
  for(auto ppn : getSharedPPNs()){

    if(ppn.present_ == 1 && ppn.ppn_ != (size_t)-1){
      //remove from inv page table
      /*SwappingThread::instance()->getIPTLock().acquire();
      SwappingThread::instance()->removeFromInvertedPageTable(ppn.ppn_, this);
      SwappingThread::instance()->getIPTLock().release();*/
      PageManager::instance()->freePPN(ppn.ppn_);
    }

    if(ppn.swapped_ == 1 && ppn.ppn_ != (size_t)-1){
      /*SwappingThread::instance()->getSwapDeviceMapLock().acquire();
      SwappingThread::instance()->removeFromSwapDeviceMap(ppn.ppn_, this);
      SwappingThread::instance()->getSwapDeviceMapLock().release();*/
    }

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

void SharedMemoryObject::ftruncate(size_t length){
  debug(SHARED_MEM, "ftruncate in shm\n");
  size_t prev_len = page_aligned_length_;
  page_aligned_length_ = length;

  size_t pages_to_alloc = length / PAGE_SIZE;
  size_t remainder = length % PAGE_SIZE;
  
  pages_to_alloc += remainder != 0 ? 1 : 0;
  if(prev_len == 0){
    getSharedPPNsLock().acquire();
    for(size_t i = 0; i < pages_to_alloc; i++){
      insertPPN(SharedPPN(-1, -1, i, false, true));
    }
    getSharedPPNsLock().release();
  } else if(prev_len > length){
    getSharedPPNsLock().acquire();
    ustl::list<SharedPPN> pages_to_free;
    ustl::copy(getSharedPPNs().begin() + pages_to_alloc, getSharedPPNs().end(), ustl::back_inserter(pages_to_free));

    SwappingThread::instance()->getIPTLock().acquire();
    SwappingThread::instance()->getSwappingLock().acquire();
    SwappingThread::instance()->getSwapDeviceMapLock().acquire();

    // TODO: locking ok???
    getMmapObjsLock().acquire();
    for(auto mmap_obj : getMmapObjs()){
      ustl::list<size_t> vpns_to_erase;
      debug(SHARED_MEM, "new mmap_obj %p %p\n", mmap_obj, mmap_obj->arch_mem_);
      ScopeLock lock(mmap_obj->getPageMapLock());
      for(auto vpn_ppn : mmap_obj->getPageMap()){
        for(auto ppn : pages_to_free){
          if(vpn_ppn.second == ppn.ppn_){
            debug(SHARED_MEM, "\tunmapped %ld %ld\n", vpn_ppn.first, vpn_ppn.second);
            mmap_obj->arch_mem_->getArchMemoryLock().acquire();
            if(mmap_obj->arch_mem_->isPageMapped(vpn_ppn.first)){ // when page is never used, it is not mapped in process
              mmap_obj->arch_mem_->unmapPage(vpn_ppn.first);
            }
            mmap_obj->arch_mem_->getArchMemoryLock().release();
            vpns_to_erase.push_back(vpn_ppn.first);
          }
        }
      }
      for(auto vpn : vpns_to_erase){
        mmap_obj->getPageMap().erase(vpn);
      }
      debug(SHARED_MEM, "size: %ld\n", mmap_obj->getPageMap().size());
      for(auto vpn_ppn : mmap_obj->getPageMap()){
        debug(SHARED_MEM, "%ld -> %ld -> mapped: %ld\n", vpn_ppn.first, vpn_ppn.second, mmap_obj->arch_mem_->isPageMapped(vpn_ppn.first));
      }
      debug(SHARED_MEM, "\n");
    }
    for(auto ppn : pages_to_free){
      if(ppn.ppn_ != (size_t)-1)
        PageManager::instance()->freePPN(ppn.ppn_);
    }
    getMmapObjsLock().release();

    SwappingThread::instance()->getSwapDeviceMapLock().release();
    SwappingThread::instance()->getIPTLock().release();
    SwappingThread::instance()->getSwappingLock().release();

    getSharedPPNs().erase(getSharedPPNs().begin() + pages_to_alloc, getSharedPPNs().end());
    getSharedPPNsLock().release(); 
  } else if(prev_len < length){
    getSharedPPNsLock().acquire();
    size_t prev_size = getSharedPPNs().size();
    for(size_t i = 0; i < pages_to_alloc - prev_size / PAGE_SIZE; i++){
      insertPPN(SharedPPN(-1, -1, i, false, true));
    }
    getSharedPPNsLock().release();
  }
}
Mutex &SharedMemoryObject::getMmapObjsLock(){
  return mmap_objs_lock;
}

ustl::list<MmapObject*> &SharedMemoryObject::getMmapObjs(){
  assert(mmap_objs_lock.isHeldBy(currentThread));    
  return mmap_objs;
}

Mutex &SharedMemoryObject::getSharedPPNsLock(){
  return shared_ppns_lock_;
}

ustl::list<SharedPPN> &SharedMemoryObject::getSharedPPNs(){
  assert(shared_ppns_lock_.isHeldBy(currentThread));    
  return shared_ppns_;
}

// void MemoryObject::setSharedPPNs(ustl::list<size_t> &ppns){
//   assert(shared_ppns_lock_.isHeldBy(currentThread));
//   debug(SHARED_MEM, "before set size: %d\n", shared_ppns_.size());
//   shared_ppns_.clear();
//   for(auto ppn : ppns){
//     shared_ppns_.push_back(ppn);
//   }
//   debug(SHARED_MEM, "after set size: %d\n", shared_ppns_.size());

// }

void SharedMemoryObject::insertPPN(SharedPPN ppn){
  assert(shared_ppns_lock_.isHeldBy(currentThread));  
  if(ppn.ppn_ != (size_t)-1)  
    assert(ustl::find(shared_ppns_, ppn) == shared_ppns_.end() && "ppn was already in this list");
  shared_ppns_.push_back(ppn);
}

bool SharedPPN::operator==(const SharedPPN &sppn) const {
  return ppn_ == sppn.ppn_;
}

     
SharedPPN &SharedPPN::operator=(const SharedPPN &rhs){
  ppn_ = rhs.ppn_;
  spn_ = rhs.spn_;
  present_ = rhs.present_;
  swapped_ = rhs.swapped_;
  index_ = rhs.index_;
  return *this;
}

SharedPPN::SharedPPN(const SharedPPN &ppn){
  this->ppn_ = ppn.ppn_;
  this->spn_= ppn.spn_;
  this->index_ = ppn.index_;
  this->present_ = ppn.present_;
  this->swapped_ = ppn.swapped_;
}
