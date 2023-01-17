#include "AgingPRA.h"
#include "SwappingThread.h"

size_t AgingPRA::findPageToEvict(){
  assert(SwappingThread::instance()->getIPTLock().isHeldBy(currentThread) && "Always hold IPT lock when finding a page to evict!");
  size_t size = SwappingThread::instance()->getInvertedPageTable().size();

  if (size == 0){
    assert(false);
    return 0;
  }

  size_t oldest_ppn = 3000;
  size_t oldest_age = 3000;

  for(size_t i = 1008; i < 2016; i++){
    PRAMetaData pra = SwappingThread::instance()->getPRAMetaData()[i];
    if(pra.in_page_table_ && pra.age_ < oldest_age){
      oldest_ppn = i;
      oldest_age = pra.age_;
      debug(SWAPPING_THREAD, "%ld %p < %p = %ld\n", oldest_ppn, pra.age_, oldest_age, pra.age_ < oldest_age);
      if(oldest_age == 0){
        break;
      }
    }
  }

  debug(SWAPPING_THREAD, "returned ppn %ld with age: %p\n", oldest_ppn, oldest_age);
  return oldest_ppn;
}

size_t AgingPRA::getPRA(){
  return Aging;
}