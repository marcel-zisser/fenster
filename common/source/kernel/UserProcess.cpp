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

size_t UserProcess::thread_count = 0;

UserProcess* UserProcess::createUserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info)
{
    UserProcess *user_process = new UserProcess(pid, filename, fs_info);

    if (user_process->fd_ >= 0)
        user_process->loader_ = new Loader(user_process->fd_);

    if (!user_process->loader_ || !user_process->loader_->loadExecutableAndInitProcess())
    {
        debug(USERPROCESS, "Error: loading %s failed!\n", filename.c_str());
        return nullptr;
    }

    auto first_thread = new UserThread(filename, user_process->fs_info_, user_process);

    user_process->thread_map_[first_thread->getTID()] = first_thread;

    ProcessRegistry::instance()->processStart(); //should also be called if you fork a process


    return user_process;
}
UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(VfsSyscall::open(filename, O_RDONLY)), fs_info_(fs_info), filename_(filename), thread_counter_(pid) {}

UserProcess::~UserProcess()
{
  assert(Scheduler::instance()->isCurrentlyCleaningUp());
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

void UserProcess::setThreadCounter(size_t threadCounter) {
  thread_counter_ = threadCounter;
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

void UserProcess::addUserThread(UserThread* thread){
  this->thread_map_[thread->getTID()] = thread;
  debug(USERPROCESS, "[PROCESS %ld] ADDED THREAD WITH ID: %ld\n", this->getPid(), thread->getTID());

}

ustl::map<size_t, UserThread *> &UserProcess::getThreadMap() {
  return thread_map_;
}


