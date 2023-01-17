#include "Scheduler.h"
#include "Thread.h"
#include "panic.h"
#include "ArchThreads.h"
#include "ArchCommon.h"
#include "kprintf.h"
#include "ArchInterrupts.h"
#include "KernelMemoryManager.h"
#include <ulist.h>
#include "backtrace.h"
#include "ArchThreads.h"
#include "Mutex.h"
#include "umap.h"
#include "ustring.h"
#include "Lock.h"
#include "UserThread.h"
#include "Syscall.h"
#include "ProcessRegistry.h"
#include "Loader.h"
#include "SwappingThread.h"
#include "AgingPRA.h"
#include "ArchMemory.h"
#include "paging-definitions.h"

ArchThreadRegisters *currentThreadRegisters;
Thread *currentThread;

Scheduler *Scheduler::instance_ = 0;

Scheduler *Scheduler::instance()
{
  if (unlikely(!instance_)){
    instance_ = new Scheduler();
    debug(SWAPPING_THREAD, "CREATED SCHEDULER\n");
  }

  return instance_;
}

Scheduler::Scheduler()
{
  block_scheduling_ = 0;
  ticks_ = 0;
  addNewThread(&cleanup_thread_);
  addNewThread(&idle_thread_);
}

uint32 Scheduler::schedule()
{
  static uint8 user_thread_delay_rounds = DELAY_USER_THREAD_ROUNDS;

  assert(!ArchInterrupts::testIFSet() && "Tried to schedule with Interrupts enabled");
  if (block_scheduling_ != 0)
  {
    debug(SCHEDULER, "schedule: currently blocked\n");
    return 0;
  }

  auto it = threads_.begin();
  for(; it != threads_.end(); ++it)
  {
    // during booting, delay user threads for
    if ((*it)->loader_) {

      if (user_thread_delay_rounds)
        continue;

      if (((UserThread*)*it)->schedulable()){
        currentThread = *it;

        currentThread->aging_counter++;
        if (currentThread->aging_counter == 15){
          currentThread->aging_counter = 0;
          age();
        }

        break;
      }

    } else if ((*it)->schedulable()) {
      currentThread = *it;
      break;
    }
  }

  if (user_threads_in_scheduler_ && user_thread_delay_rounds) {
    user_thread_delay_rounds--;
  }

  assert(it != threads_.end() && "No schedulable thread found");

  ustl::rotate(threads_.begin(), it + 1, threads_.end()); // no new/delete here - important because interrupts are disabled

  //debug(SCHEDULER, "Scheduler::schedule: new currentThread is %p %s, switch_to_userspace: %d\n", currentThread, currentThread->getName(), currentThread->switch_to_userspace_);

  uint32 ret = 1;

  if (currentThread->switch_to_userspace_ && ((UserThread*)currentThread)->isCanceledOnSchedule())
  {
    debug(SCHEDULER, "Newly scheduled thread will be canceled asynchronously.\n");
    ((UserThread*)currentThread)->setupCanceledOnSchedule();
  }

  TimeLord::switchLords(currentThread->loader_ ? ((UserThread *) currentThread)->getUserProcess()->getTimeLord() : nullptr);

  if (currentThread->switch_to_userspace_)
  {
    currentThreadRegisters = currentThread->user_registers_;
  }
  else
  {
    currentThreadRegisters = currentThread->kernel_registers_;

    ret = 0;
  }

  return ret;
}

void Scheduler::addNewThread(Thread *thread)
{
  assert(thread);
  debug(SCHEDULER, "addNewThread: %p  %zd:%s\n", thread, thread->getTID(), thread->getName());
  if (currentThread)
    ArchThreads::debugCheckNewThread(thread);
  KernelMemoryManager::instance()->getKMMLock().acquire();
  lockScheduling();
  KernelMemoryManager::instance()->getKMMLock().release();
  threads_.push_back(thread);

  if (thread->switch_to_userspace_)
    user_threads_in_scheduler_ = true;

  unlockScheduling();

}

void Scheduler::sleep()
{
  currentThread->setState(Sleeping);
  assert(block_scheduling_ == 0);
  yield();
}

void Scheduler::wake(Thread* thread_to_wake)
{
  // wait until the thread is sleeping
  while(thread_to_wake->getState() != Sleeping)
    yield();
  thread_to_wake->setState(Running);
}

void Scheduler::yield()
{
  assert(this);
  if (!ArchInterrupts::testIFSet())
  {
    assert(currentThread);
    kprintfd("Scheduler::yield: WARNING Interrupts disabled, do you really want to yield ? (currentThread %p %s)\n",
             currentThread, currentThread->name_.c_str());
    currentThread->printBacktrace();
  }

  ArchThreads::yield();
}

void Scheduler::cleanupDeadThreads()
{
  /* Before adding new functionality to this function, consider if that
     functionality could be implemented more cleanly in another place.
     (e.g. Thread/Process destructor) */

  lockScheduling();
  uint32 thread_count_max = threads_.size();
  if (thread_count_max > 1024)
    thread_count_max = 1024;
  Thread* destroy_list[thread_count_max];
  uint32 thread_count = 0;
  for (uint32 i = 0; i < threads_.size(); ++i)
  {
    Thread* tmp = threads_[i];
    if (tmp->getState() == ToBeDestroyed)
    {
      destroy_list[thread_count++] = tmp;
      threads_.erase(threads_.begin() + i); // Note: erase will not realloc!
      --i;
    }
    if (thread_count >= thread_count_max)
      break;
  }
  unlockScheduling();
  if (thread_count > 0)
  {
    for (uint32 i = 0; i < thread_count; ++i)
    {
      delete destroy_list[i];
    }
    debug(SCHEDULER, "cleanupDeadThreads: done\n");
  }
}

void Scheduler::printThreadList()
{
  lockScheduling();
  debug(SCHEDULER, "Scheduler::printThreadList: %zd Threads in List\n", threads_.size());
  for (size_t c = 0; c < threads_.size(); ++c)
    debug(SCHEDULER, "Scheduler::printThreadList: threads_[%zd]: %p  %zd:%s     [%s]\n", c, threads_[c],
          threads_[c]->getTID(), threads_[c]->getName(), Thread::threadStatePrintable[threads_[c]->state_]);
  unlockScheduling();
}

void Scheduler::lockScheduling() //not as severe as stopping Interrupts
{
  if (unlikely(ArchThreads::testSetLock(block_scheduling_, 1)))
    kpanict("FATAL ERROR: Scheduler::*: block_scheduling_ was set !! How the Hell did the program flow get here then ?\n");
}

void Scheduler::unlockScheduling()
{
  block_scheduling_ = 0;
}

bool Scheduler::isSchedulingEnabled()
{
  if (this)
    return (block_scheduling_ == 0);
  else
    return false;
}

bool Scheduler::isCurrentlyCleaningUp()
{
  return currentThread == &cleanup_thread_;
}

uint32 Scheduler::getTicks()
{
  return ticks_;
}

void Scheduler::incTicks()
{
  ++ticks_;
}

void Scheduler::printStackTraces()
{
  lockScheduling();
  debug(BACKTRACE, "printing the backtraces of <%zd> threads:\n", threads_.size());

  for (ustl::list<Thread*>::iterator it = threads_.begin(); it != threads_.end(); ++it)
  {
    (*it)->printBacktrace();
    debug(BACKTRACE, "\n");
    debug(BACKTRACE, "\n");
  }

  unlockScheduling();
}

void Scheduler::printLockingInformation()
{
  size_t thread_count;
  Thread* thread;
  lockScheduling();
  kprintfd("\n");
  debug(LOCK, "Scheduler::printLockingInformation:\n");
  for (thread_count = 0; thread_count < threads_.size(); ++thread_count)
  {
    thread = threads_[thread_count];
    if(thread->holding_lock_list_ != 0)
    {
      Lock::printHoldingList(threads_[thread_count]);
    }
  }
  for (thread_count = 0; thread_count < threads_.size(); ++thread_count)
  {
    thread = threads_[thread_count];
    if(thread->lock_waiting_on_ != 0)
    {
      debug(LOCK, "Thread %s (%p) is waiting on lock: %s (%p).\n", thread->getName(), thread,
            thread->lock_waiting_on_ ->getName(), thread->lock_waiting_on_ );
    }
  }
  debug(LOCK, "Scheduler::printLockingInformation finished\n");
  unlockScheduling();
}

void Scheduler::age(){
  for(size_t ppn = 1008; ppn < 2016; ppn++){
    PRAMetaData data = SwappingThread::instance()->getPRAMetaData()[ppn];
    if(!data.in_page_table_)
      continue;
    data.age_ = data.age_ >> 1;

    SwappingThread::instance()->getPRAMetaData()[ppn] = data;
  }

  size_t mask = 1 << 31;

  ArchMemory *am = &((UserThread*)currentThread)->getUserProcess()->getLoader()->arch_memory_;
  auto *a_mem_pml4 = (PageMapLevel4Entry *) ArchMemory::getIdentAddressOfPPN(am->page_map_level_4_);
  for (uint64 pml4_counter = 0; pml4_counter < PAGE_MAP_LEVEL_4_ENTRIES / 2; pml4_counter++)
  {

    if (a_mem_pml4[pml4_counter].present && a_mem_pml4[pml4_counter].accessed == 1)
    {
      auto *a_mem_pdpt = (PageDirPointerTableEntry *) am->getIdentAddressOfPPN(a_mem_pml4[pml4_counter].page_ppn);
      for (uint64 pdpt_counter = 0; pdpt_counter < PAGE_DIR_POINTER_TABLE_ENTRIES; pdpt_counter++)
      {
        if (a_mem_pdpt[pdpt_counter].pd.present && a_mem_pdpt[pdpt_counter].pd.accessed == 1)
        {
          auto *parent_pd = (PageDirEntry *) am->getIdentAddressOfPPN(a_mem_pdpt[pdpt_counter].pd.page_ppn);
          for (uint64 pd_counter = 0; pd_counter < PAGE_DIR_ENTRIES; pd_counter++)
          {

            if (parent_pd[pd_counter].pt.present && parent_pd[pd_counter].pt.accessed == 1)
            {
              auto *parent_pt = (PageTableEntry *) am->getIdentAddressOfPPN(parent_pd[pd_counter].pt.page_ppn);
              for (uint64 pt_counter = 0; pt_counter < PAGE_DIR_ENTRIES; pt_counter++)
              {
                if (parent_pt[pt_counter].present && parent_pt[pt_counter].accessed == 1)
                {

                  size_t ppn = parent_pt[pt_counter].page_ppn;
                  PRAMetaData data = SwappingThread::instance()->getPRAMetaData()[ppn];
                  // assert(data.in_page_table_ && "This shouldnt happen");

                  data.age_ |= mask;
                  SwappingThread::instance()->getPRAMetaData()[ppn] = data;
                  parent_pt[pt_counter].accessed = 0;
                }
              }
              parent_pd[pd_counter].pt.accessed = 0;
            }
          }
          a_mem_pdpt[pdpt_counter].pd.accessed = 0;
        }
      }
      a_mem_pml4[pml4_counter].accessed = 0;
    }
  }
}