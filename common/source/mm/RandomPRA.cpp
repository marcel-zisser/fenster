//
// Created by marcel on 04.12.22.
//

#include "RandomPRA.h"
#include "RandomGenerator.h"
#include "SwappingThread.h"

size_t RandomPRA::findPageToEvict() {
  assert(SwappingThread::instance()->getIPTLock().isHeldBy(currentThread) && "Always hold IPT lock when finding a page to evict!");
  size_t size = SwappingThread::instance()->getInvertedPageTable().size();

  if (size == 0){
    //assert(false);
    return 0;
  }
  size_t idx = RandomGenerator::getInstance()->get64BitRandomNumber() % size;
  return (SwappingThread::instance()->getInvertedPageTable().begin() + idx)->first;
}

size_t RandomPRA::getPRA(){
  return Random;
}
