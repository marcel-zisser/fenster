//
// Created by marcel on 04.12.22.
//

#include "RandomPRA.h"
#include "RandomGenerator.h"
#include "SwappingThread.h"

size_t RandomPRA::findPageToEvict() {
  assert(SwappingThread::instance()->getIPTLock().isHeldBy(currentThread) && "Always hold IPT lock when finding a page to evict!");
  size_t idx = RandomGenerator::getInstance()->get64BitRandomNumber() % SwappingThread::instance()->getInvertedPageTable().size();
  return (SwappingThread::instance()->getInvertedPageTable().begin() + idx)->first;
}
