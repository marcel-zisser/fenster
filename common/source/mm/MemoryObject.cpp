#include "MemoryObject.h"
#include "PageManager.h"
#include "debug.h"
#include "assert.h"
#include "Scheduler.h"
#include "UserThread.h"
#include "Loader.h"
#include "UserProcess.h"

MemoryObject::MemoryObject(){
  debug(SHARED_MEM, "created mem_obj\n");
}

MemoryObject::MemoryObject(const MemoryObject &mem_obj) : page_aligned_length_(mem_obj.page_aligned_length_) {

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

