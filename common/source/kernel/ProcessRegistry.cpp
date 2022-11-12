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
  auto *current_process = ((UserThread*)currentThread)->getUserProcess();
  UserProcess* check_for_loop_wait;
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
  for (check_for_loop_wait = child_process_to_wait_on->getProcessToWaitOn();
       check_for_loop_wait;
       check_for_loop_wait = check_for_loop_wait->getProcessToWaitOn()) {

    if (check_for_loop_wait == current_process) {
      debug(SYSCALL, "Deadlock: the wait will create a loop deadlock\n");
      process_map_lock_.release();
      goto exit;
    }
  }

  debug(SYSCALL, "%p is trying to wait %p\n", current_process, child_process_to_wait_on);
  current_process->setProcessToWaitOn(child_process_to_wait_on);
  child_process_to_wait_on->getWaitCondList().push_back(&current_process->getRetvalCondition());

  // wait for the child process to signal its termination - at this point child process is still running
  current_process->getRetvalCondition().wait();
  current_process->setProcessToWaitOn(nullptr);
  process_map_lock_.release();

check_dead_process_map:
  debug(PROCESS_REG, "1\n");
  dead_process_map_lock_.acquire();
  debug(PROCESS_REG, "2\n");
  if (isInDeadProcessMap(pid)) {

    debug(SYSCALL, "Process %zu is in the dead process map\n", pid);
    retval = getProcessRetVal(pid);
    debug(PROCESS_REG, "retval %d\n", retval);

    dead_process_map_.erase(pid);
    syscall_return_value = pid;
  }
  dead_process_map_lock_.release();
  debug(PROCESS_REG, "3\n");
exit:
  // Waitpid Man Page: if the value of the argument stat_loc is not a null pointer, information shall be stored in
  // the location pointed to by stat_loc.
  debug(PROCESS_REG, "4\n");
  if (stat_loc && (syscall_return_value == pid)) {
    debug(PROCESS_REG, "5\n");
    *stat_loc = retval;
  }
  debug(PROCESS_REG, "6\n");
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

size_t ProcessRegistry::closePipeFileDescriptor(size_t fd) {
  size_t retVal = -1;

  pipe_list_lock_.acquire();
  for(auto pipe : pipe_list_)
  {
    if (pipe->getWritePipeFd() == fd)
    {
      debug(PIPE, "Closing write pipe with file descriptor %ld\n", fd);
      pipe->setEof(pipe->getWriteOffset());
      pipe->changeOpenFiledescriptors(-1);
      retVal = 0;
    }

    if (pipe->getReadPipeFd() == fd)
    {
      debug(PIPE, "Closing read pipe with file descriptor %ld\n", fd);
      pipe->changeOpenFiledescriptors(-1);
      retVal = 0;
    }

    if (pipe->getNumberOfOpenFileDescriptors() == 0)
    {
      debug(PIPE, "Deleting pipe with file descriptor %ld\n", fd);
      PageManager::instance()->freePPN(pipe->getPPN());
      pipe_list_.remove(pipe);
      delete pipe;
      pipe_list_lock_.release();
      return retVal;
    }
  }
  pipe_list_lock_.release();
  return retVal;
}

size_t ProcessRegistry::writeToPipe(size_t fd, __attribute((unused)) char *buffer, size_t size) {
  pipe_list_lock_.acquire();
  Pipe *pipe = getPipeFromList(fd);

  if (pipe) {
    pipe->getPipeLock().acquire();
    pipe_list_lock_.release();
    if (pipe->getWritePipeFd() == fd) {
      size_t writable_size = (PAGE_SIZE - pipe->getWriteOffset() >= size) ? size : (PAGE_SIZE - pipe->getWriteOffset());
      memcpy((void *) (ArchMemory::getIdentAddressOfPPN(pipe->getPPN()) + pipe->getWriteOffset()), buffer,
             writable_size);
      pipe->setWriteOffset(pipe->getWriteOffset() + writable_size);

      pipe->getContentAvailable().signal();
      pipe->getPipeLock().release();
      return writable_size;
    }
  }
  pipe_list_lock_.release();

  return -1;
}

size_t ProcessRegistry::readFromPipe(size_t fd, char *buffer, size_t count) {
  pipe_list_lock_.acquire();
  Pipe* pipe = getPipeFromList(fd);

  if (pipe)
  {
    pipe->getPipeLock().acquire();
    pipe_list_lock_.release();
    if (pipe->getReadPipeFd() == fd)
    {
      if (pipe->getEof() != 0 && pipe->getReadOffset() == pipe->getEof())
      {
        pipe->getPipeLock().release();
        return 0;
      }
      debug(PROCESS_REG, "Read offset: %ld \t Write offset: %ld\n", pipe->getReadOffset(), pipe->getWriteOffset());
      if(pipe->getReadOffset() == pipe->getWriteOffset())
      {
        pipe->getContentAvailable().wait();
      }

      size_t readable_size = (count < pipe->getWriteOffset() - pipe->getReadOffset()) ? count : (pipe->getWriteOffset() - pipe->getReadOffset());
      memcpy((void*)buffer, (void*)(ArchMemory::getIdentAddressOfPPN(pipe->getPPN()) + pipe->getReadOffset()), readable_size);
      pipe->setReadOffset(pipe->getReadOffset() + readable_size);
      pipe->getPipeLock().release();
      return readable_size;
    }
    pipe->getPipeLock().release();
  }
  pipe_list_lock_.release();

  return -1;
}

Pipe* ProcessRegistry::createPipe() {
  pipe_list_lock_.acquire();
  Pipe* pipe = new Pipe();
  pipe_list_.push_back(pipe);
  pipe_list_lock_.release();

  return pipe;
}

Pipe *ProcessRegistry::getPipeFromList(size_t fd) {
  assert(pipe_list_lock_.isHeldBy(currentThread));
  Pipe* retVal = nullptr;

  for(auto pipe : pipe_list_)
  {
    if (fd == pipe->getReadPipeFd() || fd == pipe->getWritePipeFd())
      retVal = pipe;
  }

  return retVal;
}
