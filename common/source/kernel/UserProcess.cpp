#include "ProcessRegistry.h"
#include "UserProcess.h"
#include "kprintf.h"
#include "Console.h"
#include "Loader.h"
#include "VfsSyscall.h"
#include "File.h"
#include "ArchMemory.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "offsets.h"
#include "UserThread.h"

UserProcess* UserProcess::createUserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info)
{
    UserProcess *user_process = new UserProcess(pid, filename, fs_info);

    if (user_process->fd_ >= 0)
        user_process->loader_ = new Loader(user_process->fd_);

    if (!user_process->loader_ || !user_process->loader_->loadExecutableAndInitProcess())
    {
        debug(USERPROCESS, "Error: loading %s failed. Deleting process.\n", filename.c_str());
        delete user_process;
        return nullptr;
    }

    user_process->createNewUserThread(nullptr, nullptr, nullptr);
    ProcessRegistry::instance()->processStart(); //should also be called if you fork a process
    return user_process;
}

UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(VfsSyscall::open(filename, O_RDONLY)), fs_info_(fs_info), filename_(filename), thread_counter_(0),
        thread_map_lock_("UserProcess::thread_map_"), thread_counter_lock_("UserProcess::thread_counter_") {}

UserProcess *UserProcess::createChildProcess(UserProcess &parent_process) {
    auto *child_process = new UserProcess(parent_process);

    if(child_process->fd_ >= 0)
    {
        // TODO: initialize loader using copy constructor
    }

    // TODO: check the loader and load the process

    auto *calling_thread = new UserThread((UserThread&)*currentThread, child_process);
    child_process->thread_map_lock_.acquire();
    child_process->thread_map_[calling_thread->getTID()] = new UserThread::Info(calling_thread);
    child_process->thread_map_lock_.release();

    debug(USERPROCESS, "[PROCESS %ld] ADDED FORK-CALLING THREAD WITH ID: %ld\n", child_process->getPid(), calling_thread->getTID());
    ProcessRegistry::instance()->processStart();
    return child_process;
}

UserProcess::UserProcess(UserProcess &parent_process) : pid_(generateNextTid()), fd_(parent_process.fd_),
    fs_info_(new FileSystemInfo(*parent_process.fs_info_)), filename_(parent_process.filename_), thread_counter_(0),
    thread_map_lock_("ChildUserProcess::thread_map_"),
    thread_counter_lock_("ChildUserProcess::thread_counter_"){}

UserProcess::~UserProcess()
{
  assert(Scheduler::instance()->isCurrentlyCleaningUp());
  debug(USERPROCESS, "UserProcess::~UserProcess: %s\n", filename_.c_str());

  delete loader_;
  loader_ = nullptr;

  if (fd_ > 0)
    VfsSyscall::close(fd_);

  delete fs_info_;
    fs_info_ = nullptr;

  // TODO: Remove deleted process from the process registry map
  ProcessRegistry::instance()->processExit();
}

size_t UserProcess::getPid() const {
  return pid_;
}

size_t UserProcess::getThreadCounter() const {
  return thread_counter_;
}

const ustl::string &UserProcess::getFilename() const {
  return filename_;
}

int32 UserProcess::getFd() const {
  return fd_;
}

FileSystemInfo *UserProcess::getFsInfo() const {
  return fs_info_;
}

ustl::map<size_t, UserThread::Info*> &UserProcess::getThreadMap() {
  return thread_map_;
}

size_t UserProcess::generateNextTid()
{
  size_t new_threadID;
  size_t temp_counter;

  thread_map_lock_.acquire();
  thread_counter_lock_.acquire();
  // increase the temp_counter as long as there is no free spot found in the map
  for (temp_counter = 0; thread_map_.count(pid_ + thread_counter_ + temp_counter) != 0; temp_counter++){}

  thread_map_lock_.release();
  new_threadID = pid_ + thread_counter_ + temp_counter;
  thread_counter_++;
  thread_counter_lock_.release();

  debug(USERPROCESS, "[PROCESS %ld] NEW THREAD COUNTER: %ld\n",this->getPid() ,thread_counter_);

  return new_threadID;
}

UserThread* UserProcess::createNewUserThread(void* start_routine, void* arg, void* pthread_wrapper)
{
  UserThread* new_thread = new UserThread(getFilename(), generateNextTid(), getFsInfo(),
                                          this, start_routine, arg, pthread_wrapper);

  thread_map_lock_.acquire();
  thread_map_[new_thread->getTID()] = new UserThread::Info(new_thread);
  thread_map_lock_.release();

  debug(USERPROCESS, "[PROCESS %ld] ADDED THREAD WITH ID: %ld\n", getPid(), new_thread->getTID());

  return new_thread;
}

bool UserProcess::hasFinished() {
  bool retval;
  thread_counter_lock_.acquire();
  if (thread_counter_ == 0){
    retval = true;
  } else {
    retval = false;
  }
  thread_counter_lock_.release();
  return retval;
}

UserThread* UserProcess::returnUserThreadIfInMap(const size_t thread_id)
{
    thread_map_lock_.acquire();
    UserThread::Info *thread_info = nullptr;
    if (thread_map_.count(thread_id))
        thread_info = thread_map_.at(thread_id);
    thread_map_lock_.release();

    if(!thread_info) {
        return nullptr;
    }

    ScopeLock thread_pointer_lock(thread_info->thread_pointer_lock_);
    return thread_info->thread_;
}


Mutex &UserProcess::getThreadMapLock() {
  return thread_map_lock_;
}

void UserProcess::decreaseThreadCounter(){
  thread_counter_lock_.acquire();
  thread_counter_--;
  thread_counter_lock_.release();
}

UserThread *UserProcess::getFirstUserThread() {

    thread_map_lock_.acquire();
    UserThread* first_thread = thread_map_[pid_]->thread_;
    thread_map_lock_.release();

    return first_thread;
}








