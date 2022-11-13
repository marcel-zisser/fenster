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

UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(VfsSyscall::open(filename, O_RDONLY)),
        is_initialized_(true), is_exiting_(false),
        loader_(Loader::createLoader(fd_)), fs_info_(fs_info), filename_(filename),
        local_fd_map_lock_("UserProcess::local_fd_map_lock_"),
        thread_map_lock_("UserProcess::thread_map_"),
        dead_thread_map_lock_("UserProcess::dead_thread_map_"), process_to_wait_on_(nullptr),
        retval_ready_(&ProcessRegistry::instance()->getProcessMapLock(), "UserProcess::retval_ready_") {
  if (!loader_ || !fs_info_)
    is_initialized_ = false;
}

UserProcess::UserProcess(UserProcess &parent_process) :
        pid_(ProcessRegistry::instance()->generateNextPid()),
        fd_(VfsSyscall::open(parent_process.filename_, O_RDONLY)),
        is_initialized_(true), is_exiting_(false),
        loader_(Loader::copyLoader(parent_process.getLoader(), fd_)),
        fs_info_(new FileSystemInfo(*parent_process.fs_info_)),
        filename_(parent_process.filename_),
        local_fd_map_lock_(parent_process.local_fd_map_lock_.getName()),
        thread_map_lock_(parent_process.thread_map_lock_.getName()),
        dead_thread_map_lock_(parent_process.dead_thread_map_lock_.getName()), process_to_wait_on_(nullptr),
        retval_ready_(&ProcessRegistry::instance()->getProcessMapLock(), "UserProcess::retval_ready_")
{
  if (!loader_ || !fs_info_)
    is_initialized_ = false;

  for (auto fd_pair : parent_process.local_fd_map_) {
    if (fd_pair.second == fd_pipes)
      local_fd_map_[fd_pair.first] = fd_pipes;
    else{
      local_fd_map_[fd_pair.first] = VfsSyscall::copy(fd_pair.second);
    }
  }
}

UserProcess* UserProcess::createUserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info)
{
    UserProcess *user_process = new UserProcess(pid, filename, fs_info);

    if (!user_process->is_initialized_)
    {
        debug(USERPROCESS, "Error: loading %s failed. Deleting process.\n", filename.c_str());
        delete user_process; // TODO: should be deleted during cleanup thread
        return nullptr;
    }

    thread_creation_attr default_attributes = {0, 0, 0, {0}, 0, 20480, nullptr, 4096, nullptr, 1};
    user_process->createUserThread(0, 0, 0, default_attributes);
    return user_process;
}

UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(VfsSyscall::open(filename, O_RDONLY)), loader_(Loader::createLoader(fd_)),
        fs_info_(fs_info), filename_(filename), is_initialized_(true),
        thread_map_lock_("UserProcess::thread_map_"),
        dead_thread_map_lock_("UserProcess::dead_thread_map_"), open_pipes_lock_("UserProcess::open_pipes_"),
        process_to_wait_on_(nullptr),
        retval_ready_(&ProcessRegistry::instance()->getProcessMapLock(), "UserProcess::retval_ready_") {
  if (!loader_ || !fs_info_)
    is_initialized_ = false;
}

UserThread* UserProcess::createUserThread(void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr attr)
{
  UserThread* new_thread = new UserThread(this, attr, start_routine, arg, pthread_wrapper);
  size_t active_threads = increaseActiveThreads();

  thread_map_lock_.acquire();
  thread_map_[new_thread->getTID()] = new_thread;
  thread_map_lock_.release();

  debug(USERPROCESS, "[%ld] Thread added: %ld, Active threads: %zu\n", getPid(), new_thread->getTID(), active_threads);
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

  child_process->open_pipes_lock_.acquire();
  for (auto &pair : child_process->open_pipes_)
  {
    size_t open_fds = 0;
    Pipe* pipe = nullptr;
    if(pair.first != -1U)
    {
      open_fds++;
      ProcessRegistry::instance()->getPipeListLock().acquire();
      pipe = ProcessRegistry::instance()->getPipeFromList(pair.first);
      ProcessRegistry::instance()->getPipeListLock().release();
    }
    if(pair.second != -1U) {
      open_fds++;
      if(!pipe) {
        ProcessRegistry::instance()->getPipeListLock().acquire();
        pipe = ProcessRegistry::instance()->getPipeFromList(pair.second);
        ProcessRegistry::instance()->getPipeListLock().release();
      }
    }

    if (pipe)
      pipe->changeOpenFiledescriptors(open_fds);
  }
  child_process->open_pipes_lock_.release();

  child_process->copyUserThread((UserThread*)currentThread);
  return child_process;
}
UserProcess::UserProcess(UserProcess &parent_process) :
        pid_(ProcessRegistry::instance()->generateNextPid()),
        fd_(VfsSyscall::open(parent_process.filename_, O_RDONLY)),
        loader_(Loader::copyLoader(parent_process.getLoader(), fd_)),
        fs_info_(new FileSystemInfo(*parent_process.fs_info_)),
        filename_(parent_process.filename_), is_initialized_(true),
        open_pipes_(ustl::list<ustl::pair<size_t, size_t>>(parent_process.open_pipes_)),
        thread_map_lock_(parent_process.thread_map_lock_.getName()),
        dead_thread_map_lock_(parent_process.dead_thread_map_lock_.getName()),
        open_pipes_lock_(parent_process.open_pipes_lock_.getName()),
        process_to_wait_on_(nullptr),
        retval_ready_(&ProcessRegistry::instance()->getProcessMapLock(), "UserProcess::retval_ready_")
{
  if (!loader_ || !fs_info_)
    is_initialized_ = false;
}

UserThread* UserProcess::copyUserThread(UserThread* parent_thread)
{
  UserThread* child_thread = new UserThread(*parent_thread, this);
  size_t active_threads = increaseActiveThreads();

  thread_map_lock_.acquire();
  thread_map_[child_thread->getTID()] = child_thread;
  thread_map_lock_.release();

  debug(USERPROCESS, "[%ld] Thread added: %ld, Active threads: %zu\n", getPid(), child_thread->getTID(), active_threads);
  return child_thread;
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

    if (is_initialized_)
      ProcessRegistry::instance()->processExit(); //TODO:  should be in a predestructor -> holds locks
}

void UserProcess::processExit(size_t exit_code) {

  assert(((UserThread*)currentThread)->getUserProcess() == this);
  debug(USERPROCESS, "Thread %zu is exiting\n", currentThread->getTID());

  ProcessRegistry::instance()->getProcessMapLock().acquire();
  debug(USERPROCESS, "[%lu] Store return value %d in the dead thread map\n", pid_, (int)exit_code);

  ProcessRegistry::instance()->getDeadProcessMapLock().acquire();
  ProcessRegistry::instance()->getDeadProcessMap()[pid_] = (int)exit_code;
  debug(USERPROCESS, "Return value %d is available\n", ProcessRegistry::instance()->getDeadProcessMap()[pid_]);
  ProcessRegistry::instance()->getDeadProcessMapLock().release();

  for (auto & waiting_process_cond : waiting_cond_list_)
    waiting_process_cond->signal();

  ProcessRegistry::instance()->deleteFromProcessMap(pid_);
  ProcessRegistry::instance()->getProcessMapLock().release();

  setExiting();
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

ustl::map<size_t, UserThread*> &UserProcess::getThreadMap() {
  assert(thread_map_lock_.isHeldBy(currentThread));
  return thread_map_;
}

ustl::map<size_t, size_t> &UserProcess::getDeadThreadMap() {
  assert(dead_thread_map_lock_.isHeldBy(currentThread));
  return dead_thread_map_;
}

ustl::map<size_t, int32> &UserProcess::getLocalFdMap() {
  assert(local_fd_map_lock_.isHeldBy(currentThread));
  return local_fd_map_;
}

int32 UserProcess::deleteFromLocalFdMap(size_t local_fd) {
  ScopeLock lock(local_fd_map_lock_);

  if (!local_fd_map_.count(local_fd)) {
    return -1;
  }

  int32 global_kd = local_fd_map_[local_fd];
  local_fd_map_.erase(local_fd);
  debug(USERPROCESS, "Deleted local/kernel local_fd %zu/%d from the local local_fd map\n", local_fd, global_kd);

  return global_kd;
}
size_t UserProcess::insertIntoLocalFdMap(int32 global_fd) {
  if (global_fd == -1) return -1;

  ScopeLock lock(local_fd_map_lock_);

  size_t local_fd;
  do {
    local_fd = local_fd_counter_++;
  } while(local_fd_map_.count(local_fd) && local_fd != fd_stdin && local_fd != fd_stdout && local_fd != fd_stderr && local_fd != fd_pipes && local_fd != (size_t)-1);

  local_fd_map_[local_fd] = global_fd;
  debug(USERPROCESS, "Inserted local/kernel fd %zu/%d into the local fd map\n", local_fd, global_fd);

  return local_fd;
}

int32 UserProcess::getGlobalFd(size_t local_fd)
{
  if (!local_fd_map_.count(local_fd)) {
    return -1;
  }
  return local_fd_map_[local_fd];
}

size_t UserProcess::generateNextTid() {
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

UserThread* UserProcess::getUserThread(const size_t thread_id)
{
  assert(thread_map_lock_.isHeldBy(currentThread));

  UserThread *thread = nullptr;
  if (thread_map_.count(thread_id))
    thread = thread_map_.at(thread_id);

  return thread;
}

Mutex &UserProcess::getThreadMapLock() {
  return thread_map_lock_;
}

Mutex &UserProcess::getDeadThreadMapLock() {
  return dead_thread_map_lock_;
}

Mutex &UserProcess::getLocalFdListLock() {
  return local_fd_map_lock_;
}

Mutex &UserProcess::getOpenPipesLock() {
  return open_pipes_lock_;
}

size_t UserProcess::incrementThreadIDCount() {
  size_t tid;
  do {
    tid = thread_id_counter_++;
  } while(!tid);
  return tid;
}

size_t UserProcess::getThreadIDCount() {
  return thread_id_counter_;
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

void UserProcess::deleteFromThreadMap(size_t tid){
  assert(thread_map_lock_.isHeldBy(currentThread));

  if (thread_map_.count(tid)) {
    debug(USERPROCESS, "Deleting thread %lu from the thread map\n", tid);
    thread_map_.erase(tid);
    return;
  }

  assert(false && "You are trying to delete a thread that is not in the thread map");
}

void UserProcess::deleteDeadThreadFromMap(size_t tid) {
  assert(dead_thread_map_lock_.isHeldBy(currentThread));

  if (dead_thread_map_.count(tid)) {
    debug(USERPROCESS, "Deleting thread %lu from the dead thread map\n", tid);
    dead_thread_map_.erase(tid);
    return;
  }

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

    thread_map_lock_.acquire();
    for(size_t i = 0; i <= (num_stack_pages + num_guard_pages); i++)
    {
      if (loader_->arch_memory_.isPageMapped(rand + i) || isReservedVPN(rand + i) || isGuadVPN(rand + i))
      {
        found_page = false;
        break;
      }
    }
    thread_map_lock_.release();

  } while(!found_page);
  return rand;
}

uint64 UserProcess::getSpecificVPN(size_t num_stack_pages, size_t num_guard_pages, void* stack_addr)
{
  uint64 vpn = ((pointer)stack_addr / PAGE_SIZE);
  debug(USERPROCESS, "Demanded page: %ld", vpn);
  bool found_page = true;

  thread_map_lock_.acquire();
  for(size_t i = 0; i <= (num_stack_pages + num_guard_pages); i++)
  {
    if (loader_->arch_memory_.isPageMapped(vpn + i) || isReservedVPN(vpn + i) || isGuadVPN(vpn + i))
    {
      found_page = false;
      break;
    }
  }
  thread_map_lock_.release();

  if(found_page)
  {
    return vpn;
  } else {
    return getRandomVPN(num_stack_pages, num_guard_pages);
  }
}

UserThread *UserProcess::getFirstUserThread() {

    thread_map_lock_.acquire();
    UserThread* first_thread = thread_map_.begin()->second;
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
    this->deleteFromThreadMap(tid);
  }*/

  for (auto thread_info : this->getThreadMap()) {
    if (thread_info.second && thread_info.second != ((UserThread *) currentThread)) {
      thread_info.second->setCancelType(CancelType::CANCEL_ASYNCHRONOUS);
      thread_info.second->setCancelState(CancelState::CANCEL_ENABLE);
      thread_info.second->requestCancellation();
    }
  }

  this->getThreadMapLock().release();
}

bool UserProcess::isReservedVPN(size_t vpn) const
{
  assert(thread_map_lock_.isHeldBy(currentThread));
  for(auto thread_map_entry : thread_map_)
  {
    UserThread* userThread = thread_map_entry.second;
    if (userThread && vpn <= userThread->getReservedVirtualPagesRange().first && vpn >= userThread->getReservedVirtualPagesRange().second)
    {
      return true;
    }
  }
  return false;
}

bool UserProcess::isGuadVPN(size_t vpn) const
{
  assert(thread_map_lock_.isHeldBy(currentThread));
  for(auto thread_map_entry : thread_map_)
  {
    UserThread* userThread = thread_map_entry.second;
    if (userThread && vpn >= userThread->getGuardVirtualPagesRange().first && vpn <= userThread->getGuardVirtualPagesRange().second)
    {
      return true;
    }
  }
  return false;
}

void UserProcess::setExiting()
{
  ArchThreads::atomic_set(is_exiting_, 1);
}

bool UserProcess::isExiting()
{
  return ArchThreads::atomic_add(is_exiting_, 0);
}

UserProcess *UserProcess::getProcessToWaitOn() {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  return process_to_wait_on_;
}

void UserProcess::setProcessToWaitOn(UserProcess* process) {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  process_to_wait_on_ = process;
}

ustl::list<Condition*>& UserProcess::getWaitCondList() {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  return waiting_cond_list_;
}

Condition &UserProcess::getRetvalCondition() {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  return retval_ready_;
}

TimeLord* UserProcess::getTimeLord()
{
  return &time_;
}


ustl::list<ustl::pair<size_t, size_t>> &UserProcess::getOpenPipes() {
  assert(open_pipes_lock_.isHeldBy(currentThread));
  return open_pipes_;
}

size_t UserProcess::closePipeFileDescriptor(size_t fd) {
  size_t retVal = -1;

  open_pipes_lock_.acquire();
  for(auto &pair : open_pipes_)
  {
    if (pair.first == fd || pair.second == fd)
    {
      retVal = ProcessRegistry::instance()->closePipeFileDescriptor(fd);
      if (pair.first == fd)
        pair.first = -1;
      else
        pair.second = -1;
    }

    if (pair.first == -1U && pair.second == -1U)
    {
      open_pipes_.remove(pair);
      break;
    }
  }
  open_pipes_lock_.release();

  deleteFromLocalFdMap(fd);
  return retVal;
}
