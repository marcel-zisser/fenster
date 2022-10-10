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

    user_process->createNewUserThread(0);
    ProcessRegistry::instance()->processStart(); //should also be called if you fork a process
    return user_process;
}

UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(VfsSyscall::open(filename, O_RDONLY)), fs_info_(fs_info), filename_(filename), thread_counter_(0) {}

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

ustl::map<size_t, UserThread *> &UserProcess::getThreadMap() {
  return thread_map_;
}

size_t UserProcess::generateNextTid()
{
  // TODO: lock the thread_map & the thread_counter as they are shared among the threads
  size_t new_threadID;
  size_t temp_counter;

  for (temp_counter = 0; thread_map_.count(pid_ + thread_counter_ + temp_counter) != 0; temp_counter++){}

  new_threadID = pid_ + thread_counter_ + temp_counter;

  // increasing the thread_counter_ atomically
  ArchThreads::atomic_add(thread_counter_, 1);
  debug(USERPROCESS, "[PROCESS %ld] NEW THREAD COUNTER: %ld\n",this->getPid() ,thread_counter_);
  return new_threadID;
}

UserThread* UserProcess::createNewUserThread(void* start_rountine)
{
  UserThread* new_thread = new UserThread(getFilename(), generateNextTid(), getFsInfo(), this, start_rountine);
  thread_map_[new_thread->getTID()] = new_thread;

  debug(USERPROCESS, "[PROCESS %ld] ADDED THREAD WITH ID: %ld\n", getPid(), new_thread->getTID());

  return new_thread;
}


