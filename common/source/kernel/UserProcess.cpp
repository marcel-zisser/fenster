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

    user_process->loader_ = Loader::createLoader(user_process->fd_);

    if (!user_process->loader_)
    {
        debug(USERPROCESS, "Error: loading %s failed. Deleting process.\n", filename.c_str());
        delete user_process; // TODO: should be deleted during cleanup thread
        return nullptr;
    }

    user_process->createNewUserThread(0, 0, 0, 0);
    ProcessRegistry::instance()->processStart(); //should also be called if you fork a process
    return user_process;
}

UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(VfsSyscall::open(filename, O_RDONLY)), fs_info_(fs_info), filename_(filename),
        is_initialized_(false), thread_counter_(0), thread_map_lock_("UserProcess::thread_map_"),
        dead_thread_map_lock_("UserProcess::dead_thread_map_"),
        thread_counter_lock_("UserProcess::thread_counter_"),
        active_threads_lock_("UserProcess::active_threads_"),
        virtual_page_lock_("UserThread::virtual_page_") {}

UserProcess *UserProcess::createChildProcess(UserProcess &parent_process) {
  auto *child_process = new UserProcess(parent_process);

  if (child_process->getLoader() == nullptr)
  {
    debug(USERPROCESS, "Error: loading %s failed. Deleting process.\n", child_process->filename_.c_str());
    delete child_process; // TODO: should be deleted during cleanup thread
    return nullptr;
  }

  ProcessRegistry::instance()->processStart();

  auto *calling_thread = new UserThread(*(UserThread*)currentThread, child_process);
  child_process->thread_map_lock_.acquire();
  child_process->thread_map_[calling_thread->getTID()] = new UserThread::Info(calling_thread);
  child_process->thread_map_lock_.release();

  child_process->increaseActiveThreads();

  debug(USERPROCESS, "[PROCESS %ld] ADDED FORK-CALLING THREAD WITH ID: %ld\n", child_process->getPid(), calling_thread->getTID());
  ProcessRegistry::instance()->processStart();
  return child_process;
}
UserProcess::UserProcess(UserProcess &parent_process) :
        pid_(generateNextTid()), fd_(parent_process.fd_),
        fs_info_(new FileSystemInfo(*parent_process.fs_info_)), filename_(parent_process.filename_),
        is_initialized_(false), thread_counter_(0), thread_map_lock_("ChildUserProcess::thread_map_"),
        dead_thread_map_lock_("ChildUserProcess::dead_thread_map_lock"),
        thread_counter_lock_("ChildUserProcess::thread_counter_"),
        active_threads_lock_("ChildUserProcess::active_threads_lock"),
        virtual_page_lock_("ChildUserProcess::virtual_page_lock_") {

  loader_ = Loader::copyLoader(*parent_process.getLoader(), fd_);
}

UserProcess::~UserProcess()
{
  assert(Scheduler::instance()->isCurrentlyCleaningUp() || !is_initialized_);
  debug(USERPROCESS, "UserProcess::~UserProcess: %s\n", filename_.c_str());

  delete loader_;
  loader_ = nullptr;
  debug(USERPROCESS, "Deleted loader\n");

  if (fd_ > 0)
    VfsSyscall::close(fd_);

  delete fs_info_;
  fs_info_ = nullptr;
  debug(USERPROCESS, "Deleted file system info\n");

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
  assert(thread_map_lock_.isHeldBy(currentThread));
  return thread_map_;
}

ustl::map<size_t, size_t> &UserProcess::getDeadThreadMap() {
  assert(dead_thread_map_lock_.isHeldBy(currentThread));
  return dead_thread_map_;
}

size_t UserProcess::generateNextTid()
{
  size_t new_threadID;

  thread_map_lock_.acquire();
  thread_counter_lock_.acquire();
  // increase the temp_counter as long as there is no free spot found in the map
  while (thread_map_.count(thread_counter_) != 0){
    thread_counter_++;
  }

  thread_map_lock_.release();
  new_threadID = thread_counter_;

  debug(USERPROCESS, "[PROCESS %ld] NEW THREAD COUNTER: %ld\n",this->getPid() ,thread_counter_);

  thread_counter_lock_.release();

  return new_threadID;
}

UserThread* UserProcess::createNewUserThread(void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr* attr)
{
  UserThread* new_thread = new UserThread(getFilename(), generateNextTid(), getFsInfo(),
                                          this, start_routine, arg, pthread_wrapper, attr);

  thread_map_lock_.acquire();
  thread_map_[new_thread->getTID()] = new UserThread::Info(new_thread);
  thread_map_lock_.release();

  thread_counter_lock_.acquire();
  debug(USERPROCESS, "[PROCESS %ld] ADDED THREAD WITH ID: %ld ACTIVE THREADS: %ld THREAD COUNTER: %lu\n", getPid(), new_thread->getTID(), active_threads_, thread_counter_);
  thread_counter_lock_.release();

  return new_thread;
}

bool UserProcess::hasFinished() {
  bool retval;

  active_threads_lock_.acquire();

  if (active_threads_ == 0){
    retval = true;
  } else {
    retval = false;
  }

  active_threads_lock_.release();
  return retval;
}

bool UserProcess::isInDeadThreadMap(const size_t thread_id) {
  assert(dead_thread_map_lock_.isHeldBy(currentThread));

  if (dead_thread_map_.count(thread_id))
    return true;
  return false;
}

UserThread::Info* UserProcess::getUserThreadInfo(const size_t thread_id)
{
    assert(thread_map_lock_.isHeldBy(currentThread));

    UserThread::Info *thread_info = nullptr;
    if (thread_map_.count(thread_id))
        thread_info = thread_map_.at(thread_id);

    return thread_info;
}

UserThread* UserProcess::getUserThread(const size_t thread_id)
{
  auto thread_info = getUserThreadInfo(thread_id);
  return thread_info ? thread_info->thread_ : nullptr;
}

void* UserProcess::getUserReturn(__attribute__((unused)) const size_t thread_id)
{
  return 0;
}


Mutex &UserProcess::getThreadMapLock() {
  return thread_map_lock_;
}

Mutex &UserProcess::getDeadThreadMapLock() {
  return dead_thread_map_lock_;
}

Mutex &UserProcess::getVirtualPageLock() {
  return virtual_page_lock_;
}

void UserProcess::decreaseActiveThreads(){
  active_threads_lock_.acquire();
  active_threads_--;
  active_threads_lock_.release();
}

void UserProcess::increaseActiveThreads() {
  active_threads_lock_.acquire();
  active_threads_++;
  active_threads_lock_.release();
}

void UserProcess::deleteFromMap(size_t tid){
  assert(thread_map_lock_.isHeldBy(currentThread));
  assert(!thread_map_[tid]->retval_lock_.heldBy() && "The retval_ lock must be released before being deleted");

  if (thread_map_.count(tid)) {
    debug(USERPROCESS, "Deleting thread %lu from the thread map\n", tid);
    delete thread_map_[tid];
    thread_map_.erase(tid);
//    debug(USERPROCESS, "Size of the thread_map %lu\n", this->getThreadMap().size());
    return;
  }

  debug(USERPROCESS, "The thread %zu is not in the thread map\n", tid);
  assert(false && "You are trying to delete a thread that is not in the thread map");
}

void UserProcess::deleteDeadThreadFromMap(size_t tid) {
  assert(dead_thread_map_lock_.isHeldBy(currentThread));

  if (dead_thread_map_.count(tid)) {
    debug(USERPROCESS, "DELETING FROM DEAD THREAD MAP %lu\n", tid);
    dead_thread_map_.erase(tid);
    debug(SYSCALL, "SIZE OF DEAD THREAD MAP %lu\n", this->getDeadThreadMap().size());
    return;
  }

  debug(USERPROCESS, "The thread %zu is not in the dead thread map\n", tid);
  assert(false && "You are trying to delete a thread that is not in the dead thread thread map");
}

uint32 UserProcess::getRandomVPN()
{
  static uint32 prime = 5000011;
  static uint32 rand = 31337;
  static uint32 expos = 1;

  do{
    expos = expos * prime;
    rand = rand + expos;
    rand = rand % (USER_BREAK / PAGE_SIZE -1);

  } while(loader_->arch_memory_.isPageMapped(rand));
  return rand;
}

UserThread *UserProcess::getFirstUserThread() {

    thread_map_lock_.acquire();
    UserThread* first_thread = thread_map_[0]->thread_;
    thread_map_lock_.release();

    return first_thread;
}

void UserProcess::setFd(int32 fd) {
  fd_ = fd;
}

void UserProcess::setLoader(Loader *loader) {
  loader_ = loader;
}

void UserProcess::setFilename(const ustl::string &filename) {
  filename_ = filename;
}

void UserProcess::setActiveThreads(size_t activeThreads) {
  active_threads_lock_.acquire();
  active_threads_ = activeThreads;
  active_threads_lock_.release();
}

size_t UserProcess::getActiveThreads() {
  ScopeLock lock(active_threads_lock_);
  return active_threads_;
}

void UserProcess::setProcessInitializationFlag(bool flag) {
  is_initialized_ = flag;
}



