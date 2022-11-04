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

    if (!user_process->is_initialized_)
    {
        debug(USERPROCESS, "Error: loading %s failed. Deleting process.\n", filename.c_str());
        delete user_process; // TODO: should be deleted during cleanup thread
        return nullptr;
    }

    user_process->createUserThread(0, 0, 0, 0);
    return user_process;
}

UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(VfsSyscall::open(filename, O_RDONLY)), loader_(Loader::createLoader(fd_)),
        fs_info_(fs_info), filename_(filename), is_initialized_(true), is_exiting_(false),
        thread_map_lock_("UserProcess::thread_map_"),
        dead_thread_map_lock_("UserProcess::dead_thread_map_"),
        is_exiting_lock("UserProcess::is_exiting_"){
  if (!loader_ || !fs_info_)
    is_initialized_ = false;
}

UserThread* UserProcess::createUserThread(void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr* attr)
{
  UserThread* new_thread = new UserThread(this, start_routine, arg, pthread_wrapper, attr);

  size_t active_threads = increaseActiveThreads();

  thread_map_lock_.acquire();
  thread_map_[new_thread->getTID()] = new UserThread::Info(new_thread);
  thread_map_lock_.release();

  debug(USERPROCESS, "[PROCESS %ld] ADDED THREAD WITH ID: %ld ACTIVE THREADS: %ld\n", getPid(), new_thread->getTID(),
        active_threads);

  return new_thread;
}

UserProcess* UserProcess::copyUserProcess(UserProcess* parent_process) {
  auto* child_process = new UserProcess(*parent_process);

  if (!child_process->is_initialized_)
  {
    debug(USERPROCESS, "Error: loading %s failed. Deleting process.\n", child_process->filename_.c_str());
    delete child_process;
    return nullptr;
  }

  auto* child_thread = child_process->copyUserThread((UserThread*)currentThread);

  debug(USERPROCESS, "[PROCESS %ld] ADDED FORK-CALLING THREAD WITH ID: %ld\n", child_process->getPid(), child_thread->getTID());
  return child_process;
}
UserProcess::UserProcess(UserProcess &parent_process) :
        pid_(ProcessRegistry::instance()->generateNextPid()), fd_(VfsSyscall::open(parent_process.filename_, O_RDONLY)),
        loader_(Loader::copyLoader(parent_process.getLoader(), fd_)), fs_info_(new FileSystemInfo(*parent_process.fs_info_)),
        filename_(parent_process.filename_), is_initialized_(true), is_exiting_(false),
        thread_map_lock_(parent_process.thread_map_lock_.getName()),
        dead_thread_map_lock_(parent_process.dead_thread_map_lock_.getName()),
        is_exiting_lock(parent_process.is_exiting_lock.getName())
{
  if (!loader_ || !fs_info_)
    is_initialized_ = false;
}

UserThread* UserProcess::copyUserThread(UserThread* parent_thread)
{
  UserThread* child_thread = new UserThread(*parent_thread, this);
  size_t active_threads = increaseActiveThreads();

  thread_map_lock_.acquire();
  thread_map_[child_thread->getTID()] = new UserThread::Info(child_thread);
  thread_map_lock_.release();

  debug(USERPROCESS, "[PROCESS %ld] ADDED THREAD WITH ID: %ld ACTIVE THREADS: %ld THREAD COUNTER: %lu\n",
        getPid(), child_thread->getTID(), active_threads, getThreadIDCount());

  return child_thread;
}

UserProcess::Info::Info(UserProcess *process) :
        process_(process), process_requesting_wait(nullptr), waiting_processes_count_(0), is_retval_ready(false),
        retval_(0), retval_ready_(&ProcessRegistry::instance()->getProcessMapLock(), "ProcessRegistry::Info::wait_to_die_"){
}

UserProcess::~UserProcess() {
  assert(Scheduler::instance()->isCurrentlyCleaningUp() || !is_initialized_);
  debug(USERPROCESS, "UserProcess::~UserProcess: %s\n", filename_.c_str());

  delete loader_;
  loader_ = nullptr;
  debug(USERPROCESS, "Deleted loader\n");

  if (fd_ > 0)
    VfsSyscall::close(fd_);

  if (exec_fd_ > 0)
    VfsSyscall::close(exec_fd_);

  delete fs_info_;
  fs_info_ = nullptr;
  debug(USERPROCESS, "Deleted file system info\n");

  if (!ProcessRegistry::instance()->getProcessInfoFromMap(pid_)->waiting_processes_count_) {

    assert(!ProcessRegistry::instance()->getProcessInfoFromMap(pid_)->process_requesting_wait &&
           "There should be no waiting process, when the waiting processes count is 0");

    debug(USERTHREAD, "[%lu] Store return value %d in the dead thread map\n", pid_,
          ProcessRegistry::instance()->getProcessInfoFromMap(pid_)->retval_);

    ProcessRegistry::instance()->getProcessRetvalMapLock().acquire();

    ProcessRegistry::instance()->getProcessRetvalMap()[this->getPid()] =
            ProcessRegistry::instance()->getProcessInfoFromMap(pid_)->retval_;

    ProcessRegistry::instance()->getProcessRetvalMapLock().release();

    ProcessRegistry::instance()->removeFromProcessMap(this->getPid());

    if (is_initialized_)
      ProcessRegistry::instance()->processExit(); //TODO:  should be in a predestructor -> holds locks
  }
}

size_t UserProcess::getPid() const {
  return pid_;
}

const ustl::string &UserProcess::getFilename() const {
  return filename_;
}

int32 UserProcess::getFd() const {
  return fd_;
}

int32 UserProcess::getExecFd() const {
  return exec_fd_;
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
  thread_map_lock_.acquire();
  dead_thread_map_lock_.acquire();
  // increase the temp_counter as long as there is no free spot found in the map

  size_t find_free_thread_id;
  do
    find_free_thread_id = incrementThreadIDCount();
  while (thread_map_.count(find_free_thread_id) != 0 || dead_thread_map_.count(find_free_thread_id) != 0);

  dead_thread_map_lock_.release();
  thread_map_lock_.release();

  debug(USERPROCESS, "[PROCESS %ld] NEW THREAD COUNTER: %ld\n",this->getPid(), find_free_thread_id);
  return find_free_thread_id;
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

Mutex &UserProcess::getIsExitingLock() {
  return is_exiting_lock;
}

bool UserProcess::isExiting() const {
  assert(is_exiting_lock.isHeldBy(currentThread));
  return is_exiting_;
}

void UserProcess::setIsExiting(bool isExiting) {
  is_exiting_ = isExiting;
}

size_t UserProcess::incrementThreadIDCount() {
  return ArchThreads::atomic_add(thread_id_counter_, 1);
}

size_t UserProcess::getThreadIDCount() {
  return ArchThreads::atomic_add(thread_id_counter_, 0);
}


size_t UserProcess::decreaseActiveThreads() {
  return ArchThreads::atomic_add(active_threads_, -1) - 1;
}

size_t UserProcess::increaseActiveThreads() {
  return ArchThreads::atomic_add(active_threads_, 1) + 1;
}

size_t UserProcess::getActiveThreadCount() {
  return ArchThreads::atomic_add(active_threads_, 0);
}

void UserProcess::deleteFromMap(size_t tid){
  assert(thread_map_lock_.isHeldBy(currentThread));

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
    debug(USERPROCESS, "SIZE OF DEAD THREAD MAP %lu\n", this->getDeadThreadMap().size());
    return;
  }

  debug(USERPROCESS, "The thread %zu is not in the dead thread map\n", tid);
  assert(false && "You are trying to delete a thread that is not in the dead thread thread map");
}

uint64 UserProcess::getRandomVPN(size_t num_stack_pages, size_t num_guard_pages)
{
  static uint64 prime = 5000011;
  static uint64 rand = 31337;
  static uint64 expos = 1;

  bool found_page;
  do{
    found_page = true;
    expos = expos * prime;
    rand = rand + expos;
    rand = rand % (USER_BREAK / PAGE_SIZE) / 2;

    for(size_t i = 0; i <= (num_stack_pages + num_guard_pages); i++)
    {
      if (loader_->arch_memory_.isPageMapped(rand + i) || isReservedVPN(rand + i) || isGuadVPN(rand + i))
      {
        found_page = false;
        break;
      }
    }
  } while(!found_page);
  return rand;
}

uint64 UserProcess::getSpecificVPN(size_t num_stack_pages, size_t num_guard_pages, void* stack_addr)
{
  uint64 vpn = ((pointer)stack_addr / PAGE_SIZE);
  debug(USERPROCESS, "Demanded page: %ld", vpn);
  bool found_page = true;

  for(size_t i = 0; i <= (num_stack_pages + num_guard_pages); i++)
  {
    if (loader_->arch_memory_.isPageMapped(vpn + i) || isReservedVPN(vpn + i) || isGuadVPN(vpn + i))
    {
      found_page = false;
      break;
    }
  }

  if(found_page)
  {
    return vpn;
  } else {
    return getRandomVPN(num_stack_pages, num_guard_pages);
  }
}

UserThread *UserProcess::getFirstUserThread() {

    thread_map_lock_.acquire();
    UserThread* first_thread = thread_map_.begin()->second->thread_;
    thread_map_lock_.release();

    return first_thread;
}

void UserProcess::setFd(int32 fd) {
  fd_ = fd;
}

void UserProcess::setExecFd(int32 execFd) {
  exec_fd_ = execFd;
}

void UserProcess::setLoader(Loader *loader) {
  loader_ = loader;
}

void UserProcess::setFilename(const ustl::string &filename) {
  filename_ = filename;
}

void UserProcess::clearThreads(){
  this->getThreadMapLock().acquire();
  //ustl::list<size_t> tid_list;

  /*for (auto thread_info : this->getThreadMap()){
    if (thread_info.second->thread_ && thread_info.second->thread_ != ((UserThread*)currentThread)){
      assert((currentThread != nullptr) && "Current Thread should never be null");
      size_t tid = thread_info.second->thread_->getTID();
      thread_info.second->thread_->preDestructor();
      tid_list.push_back(tid);
    }
  }

  for (size_t tid : tid_list){
    debug(USERPROCESS, "Deleting Map Entry for TID %lu\n", tid);
    this->deleteFromMap(tid);
  }*/

  for (auto thread_info : this->getThreadMap()) {
    if (thread_info.second->thread_ && thread_info.second->thread_ != ((UserThread *) currentThread)) {
      thread_info.second->thread_->getCancelTypeLock().acquire();
      thread_info.second->thread_->setCancelType(CancelType::CANCEL_ASYNCHRONOUS);
      thread_info.second->thread_->getCancelTypeLock().release();

      thread_info.second->thread_->getCancelStateLock().acquire();
      thread_info.second->thread_->setCancelState(CancelState::CANCEL_ENABLE);
      thread_info.second->thread_->getCancelStateLock().release();

      thread_info.second->thread_->requestCancellation();
    }
  }

  this->getThreadMapLock().release();
}

bool UserProcess::isReservedVPN(size_t vpn) const
{
  for(auto thread_map_entry : thread_map_)
  {
    UserThread* userThread = thread_map_entry.second->thread_;
    if (userThread && vpn <= userThread->getReservedVirtualPagesRange().first && vpn >= userThread->getReservedVirtualPagesRange().second)
    {
      return true;
    }
  }
  return false;
}

bool UserProcess::isGuadVPN(size_t vpn) const
{
  for(auto thread_map_entry : thread_map_)
  {
    UserThread* userThread = thread_map_entry.second->thread_;
    if (userThread && vpn >= userThread->getGuardVirtualPagesRange().first && vpn <= userThread->getGuardVirtualPagesRange().second)
    {
      return true;
    }
  }
  return false;
}

void UserProcess::setFinished()
{
  ArchThreads::atomic_set(is_finished_, 1);
}

bool UserProcess::isFinished()
{
  return ArchThreads::atomic_add(is_finished_, 0);
}


