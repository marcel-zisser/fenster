#include "AgingPRA.h"
#include "SwappingThread.h"

size_t AgingPRA::findPageToEvict(){
  assert(SwappingThread::instance()->getIPTLock().isHeldBy(currentThread) && "Always hold IPT lock when finding a page to evict!");
  size_t size = SwappingThread::instance()->getInvertedPageTable().size();

  if (size == 0){
    //assert(false);
    return 0;
  }

  size_t oldest_ppn = 1008;
  size_t oldest_age = 0;

  oldest_age--;

  for(size_t i = 1008; i < 2016; i++){
    PRAMetaData pra = SwappingThread::instance()->getPRAMetaData()[i];
    if(pra.in_page_table_ && pra.age_ < oldest_age){
      debug(SWAPPING_THREAD, "ppn: %ld age: %p < oldest: %p = %ld\n", i, pra.age_, oldest_age, pra.age_ < oldest_age);
      oldest_ppn = i;
      oldest_age = pra.age_;
      if(oldest_age == 0){
        debug(SWAPPING_THREAD, "Age 0 found\n");
        break;
      }
    }
  }
  assert(oldest_age != 0x10);
  debug(SWAPPING_THREAD, "returned ppn %ld with age: %p\n", oldest_ppn, oldest_age);
  return oldest_ppn;
}

size_t AgingPRA::getPRA(){
  return Aging;
}