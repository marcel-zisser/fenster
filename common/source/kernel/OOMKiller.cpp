//
// Created by marcel on 04.12.22.
//

#include "OOMKiller.h"
#include "debug.h"
#include "Scheduler.h"
#include "RandomGenerator.h"
#include "ProcessRegistry.h"

OOMKiller *OOMKiller::instance_ = nullptr;

OOMKiller::OOMKiller() :
        Thread(nullptr, "OOMKiller", Thread::KERNEL_THREAD),
        oom_killer_lock_("OOMKiller::oom_killer_lock_"),
        oom_killer_start_(&oom_killer_lock_, "OOMKiller::oom_killer_start_"),
        oom_killer_done_(&oom_killer_lock_, "OOMKiller::oom_killer_done_")
{
  debug(OOM_KILLER, "OOMKiller Created\n");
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
  debug(OOM_KILLER, "OOMKiller starting to kill a process!\n");

  while (1)
  {
    oom_killer_start_.wait();
    ProcessRegistry::instance()->getProcessMapLock().acquire();
    size_t random_process_index;
    size_t i;
    bool killed_process;

    do {
      random_process_index = RandomGenerator::getInstance()->get64BitRandomNumber() % ProcessRegistry::instance()->processCount();
      i = 0;
      killed_process = true;

      for(auto process_entry : ProcessRegistry::instance()->getProcessMap())
      {
        debug(OOM_KILLER, "Exiting random process at index %ld\n", random_process_index);
        if(i++ != random_process_index)
        {
          continue;
        }

        for(auto pid : keep_alive_list_)
        {
          if (pid == process_entry.second->getPid())
          {
            killed_process = false;
            break;
          }
        }

        if(killed_process)
        {
          process_entry.second->setExiting(1);
          break;
        }

      }
    } while(!killed_process);

    ProcessRegistry::instance()->getProcessMapLock().release();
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

void OOMKiller::addKeepAliveProcess(size_t pid) {
  keep_alive_list_.push_back(pid);
}

ustl::list<size_t> &OOMKiller::getKeepAliveList() {
  return keep_alive_list_;
}
