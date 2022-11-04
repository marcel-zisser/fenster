#include "offsets.h"
#include <mm/KernelMemoryManager.h>
#include "ProcessRegistry.h"
#include "Scheduler.h"
#include "UserProcess.h"
#include "kprintf.h"
#include "VfsSyscall.h"
#include "VirtualFileSystem.h"
#include "UserThread.h"


ProcessRegistry* ProcessRegistry::instance_ = 0;

ProcessRegistry::ProcessRegistry(FileSystemInfo *root_fs_info, char const *progs[]) :
        Thread(root_fs_info, "ProcessRegistry", Thread::KERNEL_THREAD), progs_(progs), progs_running_(0),
        counter_lock_("ProcessRegistry::counter_lock_"),
        all_processes_killed_(&counter_lock_, "ProcessRegistry::all_processes_killed_"),
        process_map_lock_("ProcessRegistry::process_map_"),
        dead_process_map_lock_("ProcessRegistry::dead_process_map_lock_")
{
  instance_ = this; // instance_ is static! -> Singleton-like behaviour
}

ProcessRegistry::~ProcessRegistry()
{
}

ProcessRegistry* ProcessRegistry::instance()
{
  return instance_;
}

void ProcessRegistry::Run()
{
  if (!progs_ || !progs_[0])
    return;

  debug(PROCESS_REG, "mounting userprog-partition \n");

  debug(PROCESS_REG, "mkdir /usr\n");
  assert( !VfsSyscall::mkdir("/usr", 0) );
  debug(PROCESS_REG, "mount idea1\n");
  assert( !VfsSyscall::mount("idea1", "/usr", "minixfs", 0) );

  debug(PROCESS_REG, "mkdir /dev\n");
  assert( !VfsSyscall::mkdir("/dev", 0) );
  debug(PROCESS_REG, "mount devicefs\n");
  assert( !VfsSyscall::mount(NULL, "/dev", "devicefs", 0) );


  KernelMemoryManager::instance()->startTracing();

  for (uint32 i = 0; progs_[i]; i++)
  {
    createProcess(progs_[i]);
  }

  counter_lock_.acquire();

  while (progs_running_)
    all_processes_killed_.wait();

  counter_lock_.release();

  debug(PROCESS_REG, "unmounting userprog-partition because all processes terminated \n");

  VfsSyscall::umount("/usr", 0);
  VfsSyscall::umount("/dev", 0);
  vfs.rootUmount();

  Scheduler::instance()->printStackTraces();

  Scheduler::instance()->printThreadList();

  kill();
}

void ProcessRegistry::processExit()
{
  counter_lock_.acquire();

  if (--progs_running_ == 0)
    all_processes_killed_.signal();

  counter_lock_.release();
}

void ProcessRegistry::processStart()
{
  counter_lock_.acquire();
  ++progs_running_;
  counter_lock_.release();
}

size_t ProcessRegistry::processCount()
{
  ScopeLock lock(counter_lock_);
  return progs_running_;
}

size_t ProcessRegistry::generateNextPid()
{
  size_t new_processID;
  size_t temp_counter;

  process_map_lock_.acquire();
  // increase the temp_counter as long as there is no free spot found in the map
  // start the counter with 1 to avoid issues with fork -- better safe than sorry
  for (temp_counter = 1; process_map_.count(temp_counter) != 0; temp_counter++){
    if ((temp_counter + 1) == 0) temp_counter++;
  }

  process_map_lock_.release();
  new_processID = temp_counter;

  debug(PROCESS_REG, "newly generated process id: %ld\n", new_processID);

  return new_processID;
}

void ProcessRegistry::createProcess(const char* path)
{
  UserProcess* process = UserProcess::createUserProcess(generateNextPid(), path, new FileSystemInfo(*working_dir_));
  if(!process) {
    debug(PROCESS_REG, "failed to create userprocess %s\n", path);
    return;
  }
  processStart();

  process_map_lock_.acquire();
  process_map_[process->getPid()] = new UserProcess::Info(process);
  process_map_lock_.release();

  Scheduler::instance()->addNewThread(process->getFirstUserThread());
  debug(PROCESS_REG, "added thread %s\n", path);
}

size_t ProcessRegistry::forkProcess(UserProcess* parent_process)
{
  UserProcess* child_process = UserProcess::copyUserProcess(parent_process);
  if (!child_process) {
    debug(PROCESS_REG, "Failed to fork userprocess %ld: %s\n", parent_process->getPid(), parent_process->getFilename().c_str());
    return -1U;
  }
  debug(PROCESS_REG, "Forked user process %ld: %s\n", child_process->getPid(), child_process->getFilename().c_str());
  processStart();

  process_map_lock_.acquire();
  process_map_[child_process->getPid()] = new UserProcess::Info(child_process);
  process_map_lock_.release();

  Scheduler::instance()->addNewThread(child_process->getFirstUserThread());
  debug(PROCESS_REG, "added thread %s\n", child_process->getFirstUserThread()->getName());

  return child_process->getPid();
}

size_t ProcessRegistry::waitProcess(UserThread* wait_calling_thread, size_t pid, int *stat_loc, size_t options __attribute__((unused)))
{
  auto *current_process = wait_calling_thread->getUserProcess();
  int retval = -1;

  // check if the return value is already available
  process_map_lock_.acquire();
  dead_process_map_lock_.acquire();
  debug(PROCESS_REG, "is in retval map %d\n", isInDeadProcessMap(pid));

  if(isInDeadProcessMap(pid))
  {
    retval = getProcessRetVal(pid);
    debug(PROCESS_REG, "retval %d\n", retval);
    dead_process_map_.erase(pid);

    // Waitpid Man Page: if the value of the argument stat_loc is not a null pointer, information shall be stored in
    // the location pointed to by stat_loc.
    if(stat_loc != nullptr)
      *stat_loc = retval;

    dead_process_map_lock_.release();
    process_map_lock_.release();
    return pid;
  }
  dead_process_map_lock_.release();

  // check if the process on which wait is called is in the process map

  auto child_process_to_wait_info = getProcessInfoFromMap(pid);
  auto backtrack_process_wait_info = child_process_to_wait_info;

  if (child_process_to_wait_info == nullptr)
  {
    debug(SYSCALL, "Thread %zu of the process %zu is attempting to wait on a process %zu which is not"
                   "in the process map.\n", wait_calling_thread->getTID(), current_process->getPid(), pid);
    process_map_lock_.release();
    return -1;
  }
  auto child_process_to_wait = child_process_to_wait_info->process_;

  child_process_to_wait_info->waiting_processes_count_++;
  assert(child_process_to_wait && "Child process should NOT be null, in that case it should have been in "
                                  "the process retval map");
  // check if process is waiting on itself
  if (current_process == child_process_to_wait_info->process_requesting_wait)
  {
    debug(SYSCALL, "Thread %zu of the process %zu is attempting to wait on its process %zu \n",
          wait_calling_thread->getTID(), current_process->getPid(), pid);
    goto exit_before_child_dies;
  }

  // check for circular wait
  while (backtrack_process_wait_info->process_requesting_wait) {
    if (backtrack_process_wait_info->process_requesting_wait == child_process_to_wait) {
      debug(SYSCALL, "Deadlock: the waitpid will create a loop deadlock\n");
      goto exit_before_child_dies;
    }
    backtrack_process_wait_info = process_map_.at(backtrack_process_wait_info->process_requesting_wait->getPid());
  }

  debug(SYSCALL, "%p is trying to join %p\n", currentThread, child_process_to_wait);
  if (!child_process_to_wait_info->process_requesting_wait)
    child_process_to_wait_info->process_requesting_wait = current_process;

  // wait for the child process to signal its termination - at this point child process is still running
  if(!child_process_to_wait_info->is_retval_ready) {
    child_process_to_wait_info->retval_ready_.wait();
  }

  // check if there is already a thread that called wait on this process
  if(child_process_to_wait_info->process_requesting_wait != current_process)
  {
    debug(SYSCALL, "A thread of the process %zu is already waiting on the child process %zu\n",
          child_process_to_wait_info->process_requesting_wait->getPid(), pid);
    goto exit_after_child_dies;
  }

  // get process return value
  debug(SYSCALL, "Retval would be written now %d\n", child_process_to_wait_info->retval_);
  if (stat_loc && (pointer) stat_loc <= USER_BREAK) {
    retval = child_process_to_wait_info->retval_;  // TODO: store process return values in destructor and add broadcast
    *stat_loc = retval;
  }
  goto exit_after_child_dies;

exit_before_child_dies:
    child_process_to_wait_info->process_requesting_wait--;
    process_map_lock_.release();
    return retval;

exit_after_child_dies:
    child_process_to_wait_info->process_requesting_wait--;
    if(child_process_to_wait_info->waiting_processes_count_ == 0)
    {
      debug(SYSCALL, "All processes waiting for child to terminate have exited\n");
      removeFromProcessMap(pid);
    }
    process_map_lock_.release();
    return pid;
}

UserProcess::Info* ProcessRegistry::getProcessInfoFromMap(size_t pid) {
  assert(process_map_lock_.isHeldBy(currentThread));

  if (process_map_.count(pid))
    return process_map_[pid];
  return nullptr;
}

Mutex &ProcessRegistry::getProcessMapLock() {
  return process_map_lock_;
}

bool ProcessRegistry::isInDeadProcessMap(size_t pid) {
  assert(dead_process_map_lock_.isHeldBy(currentThread));

  if (dead_process_map_.count(pid))
    return true;
  return false;
}

int ProcessRegistry::getProcessRetVal(size_t pid) {
  return dead_process_map_.at(pid);
}


void ProcessRegistry::removeFromProcessMap(size_t pid) {
  assert(process_map_lock_.isHeldBy(currentThread));
  if (process_map_.count(pid)) {
    debug(USERPROCESS, "Deleting process %lu from the process map\n", pid);
    delete process_map_[pid];
    process_map_.erase(pid);
    return;
  }

  debug(USERPROCESS, "The process %zu is not in the process map\n", pid);
  assert(false && "You are trying to delete a process that is not in the process map");
}

Mutex &ProcessRegistry::getDeadProcessMapLock() {
  return dead_process_map_lock_;
}

ustl::map<size_t, int> &ProcessRegistry::getDeadProcessMap() {
  return dead_process_map_;
}
