#include "offsets.h"
#include <mm/KernelMemoryManager.h>
#include "ProcessRegistry.h"
#include "Scheduler.h"
#include "UserProcess.h"
#include "kprintf.h"
#include "VfsSyscall.h"
#include "VirtualFileSystem.h"
#include "UserThread.h"
#include "ArchMemory.h"
#include "PageManager.h"


ProcessRegistry* ProcessRegistry::instance_ = 0;

ProcessRegistry::ProcessRegistry(FileSystemInfo *root_fs_info, char const *progs[]) :
        Thread(root_fs_info, "ProcessRegistry", Thread::KERNEL_THREAD), progs_(progs), progs_running_(0),
        process_map_lock_("ProcessRegistry::process_map_"),
        dead_process_map_lock_("ProcessRegistry::dead_process_map_lock_"),
        pipe_list_lock_("ProcessRegistry::pipe:list_lock_"),
        counter_lock_("ProcessRegistry::counter_lock_"),
        all_processes_killed_(&counter_lock_, "ProcessRegistry::all_processes_killed_")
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

  new_processID = pid_counter++;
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
  process_map_[process->getPid()] = process;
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
  process_map_[child_process->getPid()] = child_process;
  process_map_lock_.release();

  Scheduler::instance()->addNewThread(child_process->getFirstUserThread());
  debug(PROCESS_REG, "added thread %s\n", child_process->getFirstUserThread()->getName());

  return child_process->getPid();
}

size_t ProcessRegistry::waitProcess(size_t pid, int *stat_loc, size_t options __attribute__((unused)))
{
  auto *thread_calling_waitpid = (UserThread*)currentThread;
  auto *current_process = thread_calling_waitpid->getUserProcess();
  ustl::list<UserProcess*> processes_child_is_waiting_on; // for circular wait check
  ustl::list<UserProcess*> processes_child_is_waiting_on_backtrace;
  size_t syscall_return_value = -1;
  int retval = -1;

  if(current_process->getPid() == pid)
  {
    debug(PROCESS_REG, "Thread %zu of the process %zu is attempting to wait on its process %zu \n",
          ((UserThread*)currentThread)->getTID(), current_process->getPid(), pid);
    return -1;
  }

  // check if the process on which wait is called is in the process map
  process_map_lock_.acquire();

  auto child_process_to_wait_on = getProcessFromProcessMap(pid);
  if(!isInProcessMap(pid)) {
    debug(SYSCALL, "Thread %zu of the process %zu is attempting to wait on a process %zu which is not "
                   "in the process map.\n", ((UserThread*)currentThread)->getTID(), current_process->getPid(), pid);
    process_map_lock_.release();
    goto check_dead_process_map;
  }

  // check for the circular wait

  processes_child_is_waiting_on = child_process_to_wait_on->getProcessesToWaitOn();

  while (!processes_child_is_waiting_on.empty())
  {
    auto singular_process_child_is_waiting_on = processes_child_is_waiting_on.back();
    processes_child_is_waiting_on.pop_back();
    if (current_process == singular_process_child_is_waiting_on) {
      debug(SYSCALL, "Deadlock: the wait will create a loop deadlock\n");
      process_map_lock_.release();
      goto exit;
    }
    processes_child_is_waiting_on_backtrace = singular_process_child_is_waiting_on->getProcessesToWaitOn();

    for (auto & singular_process_singular_process_child_is_waiting_on : processes_child_is_waiting_on_backtrace)
      processes_child_is_waiting_on.push_back(singular_process_singular_process_child_is_waiting_on);
  }

  debug(SYSCALL, "Thread %p of process %zu is trying to wait %p\n", thread_calling_waitpid, current_process->getPid(),
        child_process_to_wait_on);

  thread_calling_waitpid->setProcessToWaitOn(child_process_to_wait_on);
  debug(PROCESS_REG, "adding condition %p to cond list %p\n", &thread_calling_waitpid->getRetvalConditionWaitPid(), &child_process_to_wait_on->getWaitCondList());
  child_process_to_wait_on->getWaitCondList().push_back(&thread_calling_waitpid->getRetvalConditionWaitPid());
  debug(PROCESS_REG, "size of the cond list: %zu\n", child_process_to_wait_on->getWaitCondList().size());
  // wait for the child process to signal its termination - at this point child process is still running
  thread_calling_waitpid->getRetvalConditionWaitPid().wait();

  if (thread_calling_waitpid->getProcessToWaitOn() == nullptr) // in case the current_process is exiting
  {
    process_map_lock_.release();
    goto exit;
  }

  thread_calling_waitpid->setProcessToWaitOn(nullptr);
  process_map_lock_.release();

check_dead_process_map:
  dead_process_map_lock_.acquire();
  if (isInDeadProcessMap(pid)) {

    debug(SYSCALL, "Process %zu is in the dead process map\n", pid);
    retval = getProcessRetVal(pid);
    debug(PROCESS_REG, "retval %d\n", retval);

    dead_process_map_.erase(pid);
    syscall_return_value = pid;
  }
  dead_process_map_lock_.release();
exit:
  // Waitpid Man Page: if the value of the argument stat_loc is not a null pointer, information shall be stored in
  // the location pointed to by stat_loc.
  if (stat_loc && (syscall_return_value == pid)) {
    *stat_loc = retval;
  }

  return syscall_return_value;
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
  assert(dead_process_map_lock_.isHeldBy(currentThread));

  return dead_process_map_.at(pid);
}


void ProcessRegistry::deleteFromProcessMap(size_t pid) {
  assert(process_map_lock_.isHeldBy(currentThread));
  if (process_map_.count(pid)) {
    debug(USERPROCESS, "Deleting process %lu from the process map\n", pid);
    process_map_.erase(pid);
    return;
  }

  debug(USERPROCESS, "The process %zu is not in the process map\n", pid);
  assert(false && "You are trying to delete a process that is not in the process map");
}

Mutex &ProcessRegistry::getDeadProcessMapLock() {
  return dead_process_map_lock_;
}

Mutex &ProcessRegistry::getPipeListLock() {
  return pipe_list_lock_;
}

ustl::map<size_t, int> &ProcessRegistry::getDeadProcessMap() {
  assert(dead_process_map_lock_.isHeldBy(currentThread));
  return dead_process_map_;
}

bool ProcessRegistry::isInProcessMap(size_t pid) {
  assert(process_map_lock_.isHeldBy(currentThread));

  if (process_map_.count(pid))
    return true;
  return false;
}

UserProcess *ProcessRegistry::getProcessFromProcessMap(size_t pid) {
  assert(process_map_lock_.isHeldBy(currentThread));

  if (process_map_.count(pid))
    return process_map_[pid];
  return nullptr;
}

ustl::list<Pipe*> &ProcessRegistry::getPipeList() {
  assert(pipe_list_lock_.isHeldBy(currentThread));
  return pipe_list_;
}

size_t ProcessRegistry::closePipeFileDescriptor(size_t local_fd) {
  ScopeLock lock(pipe_list_lock_);

  debug(PROCESS_REG, "1 closing file descriptor: %zu\n", local_fd);
  Pipe* pipe = getPipeFromList(local_fd);
  if (!pipe) {
    return -1;
  }

  pipe->removeFd(local_fd);

  if (pipe->getNumberOfOpenReadFileDescriptors() == 0 && pipe->getNumberOfOpenWriteFileDescriptors() == 0)
  {
    pipe_list_.remove(pipe);
    delete pipe;
  }

  return 0;
}

size_t ProcessRegistry::writeToPipe(size_t local_fd, __attribute((unused)) char *buffer, size_t count) {
  ScopeLock lock(pipe_list_lock_);
  Pipe *pipe = getPipeFromList(local_fd);
  debug(PROCESS_REG, "write ProcessReg pipe: %p, fd %zu\n", pipe, local_fd);

  if (!pipe || pipe->getWritePipeFd() != local_fd)
  {
    return -1;
  }

  debug(PROCESS_REG, "write: write local_fd: %zu, read local_fd: %zu\n", pipe->getWritePipeFd(), pipe->getReadPipeFd());

  return pipe->write(buffer, count);
}

size_t ProcessRegistry::readFromPipe(size_t local_fd, char *buffer, size_t count) {
  ScopeLock lock(pipe_list_lock_);
  Pipe* pipe = getPipeFromList(local_fd);
  debug(PROCESS_REG, "read ProcessReg pipe: %p, fd: %zu\n", pipe, local_fd);

  if (!pipe || pipe->getReadPipeFd() != local_fd) {
    return -1;
  }

  debug(PROCESS_REG, "read: write local_fd: %zu, read local_fd: %zu\n", pipe->getWritePipeFd(), pipe->getReadPipeFd());

  return pipe->read(buffer, count);
}

Pipe* ProcessRegistry::createPipe(size_t local_fd_read, size_t local_fd_write) {
  assert(pipe_list_lock_.isHeldBy(currentThread)); // we will be returning a pointer which should not be accessed without the lock

  Pipe* pipe = new Pipe(local_fd_read, local_fd_write);
  pipe_list_.push_back(pipe);

  return pipe;
}

Pipe *ProcessRegistry::getPipeFromList(size_t local_fd) {
  assert(pipe_list_lock_.isHeldBy(currentThread));

  for(auto pipe : pipe_list_)
  {
    if (local_fd == pipe->getReadPipeFd() || local_fd == pipe->getWritePipeFd())
      return pipe;
  }

  return nullptr;
}
