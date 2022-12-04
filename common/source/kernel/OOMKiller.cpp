//
// Created by marcel on 04.12.22.
//

#include "OOMKiller.h"
#include "debug.h"
#include "Scheduler.h"

OOMKiller *OOMKiller::instance_ = nullptr;

OOMKiller::OOMKiller() :
        Thread(nullptr, "OOMKiller", Thread::KERNEL_THREAD),
        oom_killer_lock_("OOMKiller::oom_killer_lock_"),
        oom_killer_start_(&oom_killer_lock_, "OOMKiller::oom_killer_start_"),
        oom_killer_done_(&oom_killer_lock_, "OOMKiller::oom_killer_done_")
{
  debug(SWAPPING_THREAD, "OOMKiller Created\n");
}

OOMKiller *OOMKiller::instance() {
  if (unlikely(!instance_))
    instance_ = new OOMKiller();
  return instance_;
}

OOMKiller::~OOMKiller()
{
  assert(false && "SwappingThread destruction means that you probably have accessed an invalid pointer somewhere.");
}

void OOMKiller::kill()
{
  assert(false && "SwappingThread destruction means that you probably have accessed an invalid pointer somewhere.");
}

void OOMKiller::Run()
{
  oom_killer_lock_.acquire();
  while (1)
  {
    oom_killer_start_.wait();
    //Kill a random process --> Need Source of randomness
    oom_killer_done_.broadcast();

    Scheduler::instance()->yield();
  }
}

Mutex &OOMKiller::getOomKillerLock() {
  return oom_killer_lock_;
}

Condition &OOMKiller::getOomKillerStart() {
  return oom_killer_start_;
}

Condition &OOMKiller::getOomKillerDone() {
  return oom_killer_done_;
}
