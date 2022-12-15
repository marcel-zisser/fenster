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
#include "FileDescriptor.h"
#include "DescriptorDecryptor.h"

UserProcess::UserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info) :
        pid_(pid), fd_(),
        is_initialized_(true), is_exiting_(false),
        loader_(), fs_info_(fs_info), filename_(filename),
        local_fd_map_lock_("UserProcess::local_fd_map_lock_"),
        thread_map_lock_("UserProcess::thread_map_"),
        dead_thread_map_lock_("UserProcess::dead_thread_map_"),
        shared_vpns_lock_("UserProcess::shared_vpns_lock_") {

  fd_ = VfsSyscall::open(filename, O_RDONLY); // has to be called after fs_info is initialized
  loader_ = Loader::createLoader(fd_); // consequentially, this comes after (won't boot otherwise)
  // map reserved fds
  local_fd_map_[fd_stdin] = new DescriptorDecryptor(fd_stdin, fd_stdin, this);
  local_fd_map_[fd_stdout] = new DescriptorDecryptor(fd_stdout, fd_stdout, this);
  local_fd_map_[fd_stderr] = new DescriptorDecryptor(fd_stderr, fd_stderr, this);
  // fd_pipes is never a valid fd, it is used internally to mark other fds as pipe fds
  local_fd_map_[fd_pipes] = new DescriptorDecryptor(fd_pipes, -1, this);

  if (!loader_ || !fs_info_)
    is_initialized_ = false;
}

UserProcess::UserProcess(UserProcess &parent_process) :
        pid_(ProcessRegistry::instance()->generateNextPid()),
        fd_(),
        is_initialized_(true), is_exiting_(false),
        loader_(),
        fs_info_(new FileSystemInfo(*parent_process.fs_info_)),
        filename_(parent_process.filename_),
        local_fd_map_lock_(parent_process.local_fd_map_lock_.getName()),
        thread_map_lock_(parent_process.thread_map_lock_.getName()),
        dead_thread_map_lock_(parent_process.dead_thread_map_lock_.getName()),
        shared_vpns_lock_(parent_process.shared_vpns_lock_.getName()),
        shared_vpns_(parent_process.shared_vpns_)
{
  parent_process.loader_->arch_memory_.getArchMemoryLock().acquire();
  // map all shared virtual unmapped pages that they are copied to the forked process
  for(auto x : shared_vpns_){ 
    if(!parent_process.loader_->arch_memory_.isPageMapped(x.first)){
      bool vpn = parent_process.loader_->arch_memory_.mapPage(x.first, PageManager::instance()->allocPPN(), 1);
      assert(vpn != 0);
      ArchMemoryMapping m =parent_process.loader_->arch_memory_.resolveMapping(x.first);
      m.pt[m.pti].shared = x.second.shared;
    }
  }
  parent_process.loader_->arch_memory_.getArchMemoryLock().release();
  fd_ = VfsSyscall::open(parent_process.filename_, O_RDONLY); // has to be called after fs_info is initialized
  loader_ = Loader::copyLoader(parent_process.getLoader(), fd_); // consequentially, this comes after (won't boot otherwise)

  if (!loader_ || !fs_info_)
    is_initialized_ = false;

  if (is_initialized_)
  {
    parent_process.local_fd_map_lock_.acquire();
    for (auto parent_mapping: parent_process.local_fd_map_)
    {
      local_fd_map_[parent_mapping.first] = new DescriptorDecryptor(*parent_mapping.second, this);
    }
    parent_process.local_fd_map_lock_.release();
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

  child_process->copyUserThread((UserThread*)currentThread);
  return child_process;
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

  if (fd_ != -1)
    VfsSyscall::close(fd_);

  if (exec_fd_ != -1)
    VfsSyscall::close(exec_fd_);

  delete fs_info_;
  fs_info_ = nullptr;
  debug(USERPROCESS, "Deleted file system info\n");

  for (auto fd_pair : local_fd_map_){
    fd_pair.second->closeDescriptor();
    if(fd_pair.second->getShmObject() != nullptr){ // maybe condition variable?
      if(fd_pair.second->getShmObject()->getReferenceCount() == 0){
        delete fd_pair.second->getShmObject();
      }
    }
    delete fd_pair.second;
  }

  ProcessRegistry::instance()->getProcessMapLock().acquire();
  for (auto & waiting_process_cond : waiting_cond_list_) {
    waiting_process_cond->signal();
  }

  debug(USERPROCESS, "Deleted the local fd map\n");
  ProcessRegistry::instance()->deleteFromProcessMap(pid_);
  ProcessRegistry::instance()->getProcessMapLock().release();

  if (is_initialized_)
    ProcessRegistry::instance()->processExit();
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

  wakeUpWaitingThreadsOnProcessExit();

  ProcessRegistry::instance()->deleteFromProcessMap(pid_);
  ProcessRegistry::instance()->getProcessMapLock().release();

  setExiting();
}

void UserProcess::wakeUpWaitingThreadsOnProcessExit() {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));

  thread_map_lock_.acquire();
  for (auto &thread : thread_map_)
  {
    if (thread.second->getProcessToWaitOn())
    {
      thread.second->getProcessToWaitOn()->getWaitCondList().remove(&thread.second->getRetvalConditionWaitPid());
      thread.second->getRetvalConditionWaitPid().signal();
    }
  }
  thread_map_lock_.release();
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

DescriptorDecryptor* UserProcess::deleteFromLocalFdMap(size_t local_fd) {
  assert(local_fd_map_lock_.isHeldBy(currentThread) && "Hold the lock before calling and make sure to open a reference before releasing the lock");

  if (!local_fd_map_.count(local_fd)) {
    return nullptr;
  }

  DescriptorDecryptor* global_fd = local_fd_map_[local_fd];
  local_fd_map_.erase(local_fd);
  debug(USERPROCESS, "Deleted local/global fd %zu/%d from the local fd map\n", local_fd, global_fd->getGlobalFd());

  return global_fd;
}

ustl::map<size_t, DescriptorDecryptor*> &UserProcess::getLocalFdMap(){
  assert(local_fd_map_lock_.isHeldBy(currentThread) && "Hold the lock before calling");
  return local_fd_map_;
}


size_t UserProcess::unlinkShmObj(SharedMemoryObject* shm_obj){
  assert(local_fd_map_lock_.isHeldBy(currentThread) && "Hold the lock before calling and make sure to open a reference before releasing the lock");

  for(auto &it : local_fd_map_){
    if(it.second->getShmObject() == shm_obj){
      return it.second->closeReference();
    }
  }
  return -1;
}

DescriptorDecryptor* UserProcess::insertIntoLocalFdMap(int32 global_fd) {
  assert(local_fd_map_lock_.isHeldBy(currentThread) && "Hold the lock before calling and make sure to open a reference before releasing the lock");

  if (global_fd == -1)
    return nullptr;

  size_t local_fd;
  do {
    local_fd = local_fd_counter_++;
  } while(local_fd_map_.count(local_fd) && !FileDescriptor::isReservedFd(local_fd));

  local_fd_map_[local_fd] = new DescriptorDecryptor(global_fd, local_fd, this);
  debug(USERPROCESS, "Inserted local/global fd %zu/%d into the local fd map\n", local_fd, global_fd);

  return local_fd_map_[local_fd];
}

DescriptorDecryptor* UserProcess::insertIntoLocalFdMap(SharedMemoryObject* shm_object) {
  assert(local_fd_map_lock_.isHeldBy(currentThread) && "Hold the lock before calling and make sure to open a reference before releasing the lock");

  size_t local_fd;
  do {
    local_fd = local_fd_counter_++;
  } while(local_fd_map_.count(local_fd) && !FileDescriptor::isReservedFd(local_fd));

  local_fd_map_[local_fd] = new DescriptorDecryptor(shm_object, local_fd, this);
  debug(USERPROCESS, "Inserted local/shm_object fd %zu/%p into the local fd map\n", local_fd, shm_object);

  return local_fd_map_[local_fd];
}

DescriptorDecryptor* UserProcess::insertIntoLocalFdMap(int32 global_fd, size_t local_fd) {
  if (local_fd_map_.count(local_fd))
  {
    return nullptr;
  }
  local_fd_map_[local_fd] = new DescriptorDecryptor(global_fd, local_fd, this);

  return local_fd_map_[local_fd];
}

size_t UserProcess::getNextLowestUnusedFd() {

  size_t fd_counter = 4;

  do {
    fd_counter++;
  } while(local_fd_map_.count(fd_counter) && !FileDescriptor::isReservedFd(fd_counter));

  return fd_counter;
}

DescriptorDecryptor* UserProcess::getDescriptorDecryptor(size_t local_fd)
{
  assert(local_fd_map_lock_.isHeldBy(currentThread) && "Hold the lock before calling and make sure to open a reference before releasing the lock");

  if (!local_fd_map_.count(local_fd))
    return nullptr;

  local_fd_map_[local_fd]->openReference();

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

Mutex &UserProcess::getLocalFdMapLock() {
  return local_fd_map_lock_;
}

size_t UserProcess::incrementThreadIDCount() {
  size_t tid;
  do {
    tid = thread_id_counter_++;
  } while(!tid);
  return tid;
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

void UserProcess::setLoader(Loader *loader) {
  loader_ = loader;
}

void UserProcess::setFilename(const ustl::string &filename) {
  filename_ = filename;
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

bool UserProcess::isSharedVPN(size_t vpn) const {
  // assert(shared_vpns_lock_.isHeldBy(currentThread));

  if(shared_vpns_.count(vpn)){
    return true;
  }
  return false;
}

void UserProcess::setExiting(size_t exiting)
{
  ArchThreads::atomic_set(is_exiting_, exiting);
}

bool UserProcess::isExiting()
{
  return ArchThreads::atomic_add(is_exiting_, 0);
}

ustl::list<Condition*>& UserProcess::getWaitCondList() {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  return waiting_cond_list_;
}

TimeLord* UserProcess::getTimeLord()
{
  return &time_;
}

ustl::list<UserProcess *> UserProcess::getProcessesToWaitOn() {

  ustl::list<UserProcess*> processes_child_is_waiting_on;

  ScopeLock lock(thread_map_lock_);
  for (auto thread : getThreadMap())
  {
    if (thread.second->getProcessToWaitOn())
      processes_child_is_waiting_on.push_back(thread.second->getProcessToWaitOn());
  }

  return processes_child_is_waiting_on;
}

Mutex &UserProcess::getSharedVpnsLock(){
  return shared_vpns_lock_;
}


ustl::map<size_t, UserProcess::shared_vpn>& UserProcess::getSharedVpns(){
  return shared_vpns_;
}

void UserProcess::insertSharedVpn(size_t vpn, shared_vpn prot){
  assert(shared_vpns_lock_.isHeldBy(currentThread));
  shared_vpns_.push_back({vpn, prot});
}