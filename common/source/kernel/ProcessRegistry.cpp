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
    process_map_lock_("ProcessRegistry::process_map_")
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
  // start the counter with 1 to avoid issues with fork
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

  if(!process)
  {
      debug(PROCESS_REG, "failed to create userprocess %s\n", path);
      return;
  }
  debug(PROCESS_REG, "created userprocess %ld: %s\n", process->getPid(), path);

  process_map_lock_.acquire();
  process_map_[process->getPid()] = process;
  process_map_lock_.release();
  debug(PROCESS_REG, "wtf\n");

  Scheduler::instance()->addNewThread( process->getFirstUserThread() );
  debug(PROCESS_REG, "added thread %s\n", path);
}

size_t ProcessRegistry::forkParentProcess(UserProcess* parent_process)
{
  // TODO: when would fork fail and return is -1? - add this case

  UserProcess* child_process = UserProcess::createChildProcess(*parent_process);
  auto* fork_calling_thread = (UserThread*)currentThread;

  assert(fork_calling_thread != nullptr);

  auto* first_thread = new UserThread(*fork_calling_thread, child_process);
  child_process->getThreadMapLock().acquire();
  child_process->getThreadMap()[first_thread->getTID()] = new UserThread::Info(first_thread);
  child_process->getThreadMapLock().release();

  debug(PROCESS_REG, "Forked user process %ld: %s\n", child_process->getPid(), child_process->getFilename().c_str());

  child_process->increaseActiveThreads();

  debug(USERPROCESS, "[FORKED PROCESS %ld] ADDED THE FIRST THREAD WITH ID: %ld ACTIVE THREADS: %ld\n",
        child_process->getPid(), first_thread->getTID(), child_process->getActiveThreads());

  child_process->setProcessInitializationFlag(true);

  process_map_lock_.acquire();
  process_map_[child_process->getPid()] = child_process;
  process_map_lock_.release();

  debug(PROCESS_REG, "Inserted forked user process %ld: %s, in the process map\n", child_process->getPid(),
        child_process->getFilename().c_str());

  Scheduler::instance()->addNewThread( child_process->getFirstUserThread() );

  return child_process->getPid();
}
