#include "UserThread.h"
#include "UserProcess.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"
#include "assert.h"
#include "ArchMemory.h"
#include "ArchInterrupts.h"
#include "Syscall.h"
#include "ProcessRegistry.h"

UserThread::UserThread(UserProcess *user_process, thread_creation_attr attr,void* start_routine, void* arg, void* pthread_wrapper,
                        uint32 terminal_number) :
        Thread(user_process->getFsInfo(), user_process->getFilename(), Thread::USER_THREAD,
                   user_process->generateNextTid(), user_process->getLoader()),
        userthread_swapping_lock("UserThread::userthread_swapping_lock"), user_process_(user_process), cancel_queued_(false),
        cancel_state_((uint8)CancelState::CANCEL_ENABLE),
        cancel_type_((uint8)CancelType::CANCEL_DEFERRED),
        detached_(false),  end_of_sleep_rdtsc_(0), thread_to_join_(nullptr),
        retval_ready_(&user_process_->getThreadMapLock(), "UserThread::retval_ready_"),
        process_to_wait_on_(nullptr),
        retval_ready_waitpid_(&ProcessRegistry::instance()->getProcessMapLock(), "UserProcess::retval_ready_"),
        mutex_sleeper_pointer_(0), mutex_schedule_(0)
{
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    applyCreationAttributes(attr);
    createUserRegistersAndStack(attr.stacksize, attr.guardsize, attr.stackaddr);

    initializeStartRoutineRegisters(start_routine, arg, pthread_wrapper);

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));

    debug(USERTHREAD, "Stack-Pointer of new Thread: %zx\n" ,user_registers_->rsp);
    debug(USERTHREAD, "ctor: Done loading %s\n", name_.c_str());

    switch_to_userspace_ = 1;
}

UserThread::UserThread(UserThread &parent_thread, UserProcess *child_process) :
        Thread(parent_thread, child_process),
        userthread_swapping_lock("UserThread::userthread_swapping_lock"), user_process_(child_process), virtual_pages_list_(parent_thread.virtual_pages_list_),
        reserved_virtual_pages_range_(parent_thread.reserved_virtual_pages_range_),
        guard_virtual_pages_range_(parent_thread.guard_virtual_pages_range_), cancel_queued_(false),
        cancel_state_(0),cancel_type_(0),
        detached_(false),  end_of_sleep_rdtsc_(0),
        thread_to_join_(nullptr), retval_ready_(&user_process_->getThreadMapLock(), "UserThread::retval_ready_"),
        process_to_wait_on_(nullptr),
        retval_ready_waitpid_(&ProcessRegistry::instance()->getProcessMapLock(), "UserProcess::retval_ready_"),
        mutex_sleeper_pointer_(0), mutex_schedule_(0)
{
    if (parent_thread.detached_){
      detached_ = true;
    }
    cancel_type_ += parent_thread.cancel_type_;
    cancel_state_ += parent_thread.cancel_state_;

    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    copyUserRegistersAndStack(&parent_thread);
}

UserThread::~UserThread()
{
  size_t active_threads = user_process_->decreaseActiveThreads();
  debug(USERTHREAD, "UserThread::~UserThread of Thread %ld. Number of active threads : %zu\n",
        getTID(), active_threads);

  if (active_threads == 0) {
    delete user_process_;
    user_process_= nullptr;
  }

  // Some Contents moved to Pre-Destructor
}

void UserThread::preDestructor(){
  debug(USERTHREAD, "UserThread::Pre-Destructor of Thread %zu\n", this->getTID());

  mutex_schedule_ = nullptr;
  mutex_sleeper_pointer_ = nullptr;

  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  loader_->arch_memory_.getArchMemoryLock().acquire();
  for(auto vpn : virtual_pages_list_)
  {
    loader_->arch_memory_.unmapPage(vpn);
  }
  loader_->arch_memory_.getArchMemoryLock().release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();

  virtual_pages_list_.clear();
  debug(USERTHREAD, "Unmapped all VPNs for UserThread %zu\n", getTID());

  reserved_virtual_pages_range_.first = reserved_virtual_pages_range_.second = -1;
  guard_virtual_pages_range_.first = guard_virtual_pages_range_.second = -1;

  this->kill();
}

void UserThread::Run()
{
    debug(USERTHREAD, "Run: Fail-safe kernel panic - you probably have forgotten to set switch_to_userspace_ = 1\n");
    assert(false);
}

UserProcess* UserThread::getUserProcess() const {
  return user_process_;
}

/**
 * Requests the cancellation of the current thread and set cancel_queued_ to true.
 * If cancel type is async, thread exits immediately
 */
void UserThread::requestCancellation() {
    this->cancel_queued_ = true;
}

/**
 * Getter for cancel_queued_
 * @return is thread cancel is queued
 */
bool UserThread::isCancelQueued() const {
    return cancel_queued_;
}

/**
 * Getter for the cancel state
 * @return Current cancel state
 */
CancelState UserThread::getCancelState() const {
    return CancelState(cancel_state_.load());
}

/**
 * Setter for the cancel state
 * @param cancelState New cancel state
 */
void UserThread::setCancelState(CancelState cancelState) {
    cancel_state_.store((uint8)cancelState);
}

/**
 * Getter for the cancel type
 * @return Current cancel type
 */
CancelType UserThread::getCancelType() {
    return CancelType(cancel_type_.load());
}

/**
 * Setter for the cancel type
 * @param cancelType New cancel type
 */
void UserThread::setCancelType(CancelType cancelType) {
    cancel_type_.store((uint8)cancelType);
}

void UserThread::threadExit(size_t retval) {
  assert(currentThread == this && "You should not call exit on other threads");
  debug(USERTHREAD, "Thread %zu is exiting\n", currentThread->getTID());

  user_process_->getThreadMapLock().acquire();

  debug(USERTHREAD, "[%lu] Store return value %zu in the dead thread map\n", this->getTID(), retval);

  if (!this->detached_) {
    user_process_->getDeadThreadMapLock().acquire();

    assert(!user_process_->isInDeadThreadMap(getTID()) && "dead thread map already has an entry for this thread (shouldn't happen)");
    user_process_->getDeadThreadMap()[this->getTID()] = retval;

    debug(USERTHREAD, "Return value %zu is available to join\n" , user_process_->getDeadThreadMap()[this->getTID()]);
    user_process_->getDeadThreadMapLock().release();

    for (auto & joiner : joiner_cond_list_)
      joiner->signal();
  }

  user_process_->deleteFromThreadMap(this->getTID());
  user_process_->getThreadMapLock().release();
  this->preDestructor();

  assert(0 && "END OF PTHREAD EXIT - This should never happen");
}

bool UserThread::isDetached() const {
    return detached_;
}

void UserThread::setDetached(bool detached) {
    detached_ = detached;

    if (detached_) {
      for (auto & joiner : joiner_cond_list_)
        joiner->signal();
    }
}

ustl::list<size_t> &UserThread::getVirtualPagesList() {
  return virtual_pages_list_;
}

ustl::pair<size_t, size_t> &UserThread::getReservedVirtualPagesRange() {
  return reserved_virtual_pages_range_;
}

ustl::pair<size_t, size_t> &UserThread::getGuardVirtualPagesRange() {
  return guard_virtual_pages_range_;
}

void UserThread::createUserRegistersAndStack(size_t stacksize, size_t guardsize, void* stack_addr){
  size_t num_reserved_pages = (stacksize % PAGE_SIZE == 0) ? (stacksize / PAGE_SIZE) - 1 : ((stacksize / PAGE_SIZE));
  size_t num_guard_pages = (guardsize % PAGE_SIZE == 0) ? (guardsize / PAGE_SIZE) : ((guardsize / PAGE_SIZE) + 1);

  PagePreallocator preallocator(4);
  size_t stack_physical_page = preallocator.peekLastPage();

  virtual_pages_list_.clear();
  reserved_virtual_pages_range_.first = reserved_virtual_pages_range_.second = -1;
  guard_virtual_pages_range_.first = guard_virtual_pages_range_.second = -1;

  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  loader_->arch_memory_.getArchMemoryLock().acquire();

  if (stack_addr && (pointer)stack_addr < USER_BREAK) {
    virtual_pages_list_.push_back(user_process_->getSpecificVPN(num_reserved_pages, num_guard_pages, stack_addr));
  } else {
    virtual_pages_list_.push_back(user_process_->getRandomVPN(num_reserved_pages, num_guard_pages));
  }

  bool vpn_mapped = loader_->arch_memory_.mapPage(virtual_pages_list_.back(), &preallocator, 1);
  loader_->arch_memory_.getArchMemoryLock().release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();
  assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");
  // debug(USERTHREAD, "Mapped VPN %ld to PPN %ld\n", virtual_pages_list_.back(), stack_physical_page);
  // Set reserved and guard ranges after vpn has for sure been mapped
  reserved_virtual_pages_range_.first = virtual_pages_list_.back() - 1;
  reserved_virtual_pages_range_.second = virtual_pages_list_.back() - num_reserved_pages;
  guard_virtual_pages_range_.first = virtual_pages_list_.back() - num_reserved_pages - 1;
  guard_virtual_pages_range_.second = virtual_pages_list_.back() - num_reserved_pages - num_guard_pages;

  debug(USERTHREAD, "Reserved Range for thread %ld with VPN %ld: %ld-%ld\n",
        getTID(), virtual_pages_list_.back(), reserved_virtual_pages_range_.first, reserved_virtual_pages_range_.second);
  debug(USERTHREAD, "Guard Range for thread %ld with VPN %ld: %ld-%ld\n",
        getTID(), virtual_pages_list_.back(), guard_virtual_pages_range_.first, guard_virtual_pages_range_.second);

  size_t* stack_pointer = moveStackForLockAttributes(stack_physical_page);

  ArchThreads::createUserRegisters(user_registers_, loader_->getEntryFunction(),
                                   (void*)stack_pointer, getKernelStackStartPointer());
  ArchThreads::setAddressSpace(this, loader_->arch_memory_);
}

void UserThread::copyUserRegistersAndStack(UserThread* parent_thread) {

  //loader_->arch_memory_.getArchMemoryLock().acquire();
  virtual_pages_list_ = ustl::list<size_t>(parent_thread->virtual_pages_list_);
  //assert(!loader_->arch_memory_.isPageMapped(virtual_pages_list_[0]));

  ArchThreads::copyUserRegisters(user_registers_, parent_thread->user_registers_, getKernelStackStartPointer());
  ArchThreads::setAddressSpace(this, loader_->arch_memory_);

  /*for (size_t virtual_page_index = 0; virtual_page_index < virtual_pages_list_.size(); ++virtual_page_index)
  {
    size_t stack_physical_page = PageManager::instance()->allocPPN();
    bool vpn_mapped = loader_->arch_memory_.mapPage(virtual_pages_list_[virtual_page_index], stack_physical_page, 1);
    assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");

    uint64 parent_ppn = parent_thread->loader_->arch_memory_.resolveMapping(parent_thread->virtual_pages_list_[virtual_page_index]).page_ppn;
    memcpy((void*)ArchMemory::getIdentAddressOfPPN(stack_physical_page), (void*)ArchMemory::getIdentAddressOfPPN(parent_ppn), PAGE_SIZE);
  }*/

  //loader_->arch_memory_.getArchMemoryLock().release();
}


void UserThread::initializeStartRoutineRegisters(void* start_routine, void* arg, void* pthread_wrapper) {

  // when the thread access the parameters it is in the user space, so it will crash if the addresses are kernel addresses
  if (pthread_wrapper) {
    ArchThreads::atomic_set(user_registers_->rip, (pointer) pthread_wrapper);
  }

  if (start_routine) {
    ArchThreads::atomic_set(user_registers_->rdi, (pointer) start_routine);
    if (arg)
      ArchThreads::atomic_set(user_registers_->rsi, (pointer) arg);
  }
}

size_t* UserThread::moveStackForLockAttributes(size_t ppn){
  size_t* physical_stack = (size_t*) ArchMemory::getIdentAddressOfPPN(ppn);
  //debug(USERTHREAD, "Address: %p\n", physical_stack);

  physical_stack = physical_stack + PAGE_SIZE/8;

  physical_stack--;
  mutex_schedule_ = physical_stack;
  *physical_stack = 1;

  physical_stack--;
  mutex_sleeper_pointer_ = physical_stack;
  *physical_stack = 0;

  //debug(USERTHREAD, "Address: %p %lu\n", physical_stack, *physical_stack);

  size_t* stack_pointer = (size_t*) getUserStackPageStart();
  stack_pointer--;
  stack_pointer--;

  return stack_pointer;
}

void UserThread::applyCreationAttributes(thread_creation_attr attr)
{
    if (attr.detach_state == 0 || attr.detach_state == 1)
      this->detached_ = attr.detach_state;
}

void* UserThread::getUserStackPageStart() const {
  //assert(loader_->arch_memory_.getArchMemoryLock().isHeldBy(currentThread));
  return (void*) (USER_BREAK - PAGE_SIZE * ((USER_BREAK / PAGE_SIZE) - virtual_pages_list_[0] - 1));
}

void UserThread::usleep(size_t usec) {
  end_of_sleep_rdtsc_ = TimeLord::getEndOfSleepRdtsc(usec);
  Scheduler::instance()->yield();
}

bool UserThread::isSleeping() const {
  return end_of_sleep_rdtsc_ > TimeLord::getCurrentRdtsc();
}

bool UserThread::schedulable()
{
  bool retval;
  /*if (this->mutex_schedule_ != nullptr){
    retval = Thread::schedulable() && !isSleeping() && (*mutex_schedule_ || user_process_->isExiting());
  } else {
    retval = Thread::schedulable() && !isSleeping();
  }*/
  retval = Thread::schedulable() && !isSleeping();
  //bool retval = Thread::schedulable() && !isSleeping();
  if (retval == true){
    //debug(SCHEDULER, "THREAD %lu %p %d schedulable\n", this->getTID(), this->mutex_sleeper_pointer_, *mutex_schedule_);
  }
  return retval;
}

bool UserThread::isCanceledOnSyscall()
{
  if ((getCancelState() == CancelState::CANCEL_ENABLE) && isCancelQueued())
  {
    return true;
  }
  else if (user_process_->isExiting())
  {
    return true;
  }
  return false;
}

bool UserThread::isCanceledOnSchedule()
{
  if (isCancelQueued() && (getCancelState() == CancelState::CANCEL_ENABLE) && (getCancelType() == CancelType::CANCEL_ASYNCHRONOUS))
  {
    return true;
  }
  else if (user_process_->isExiting())
  {
    return true;
  }
  return false;
}

void UserThread::setupCanceledOnSchedule()
{
  switch_to_userspace_ = 0;
  kernel_registers_->rdi = (pointer)-1;
  kernel_registers_->rip = (pointer)&Syscall::pthread_exit;
  currentThreadRegisters = kernel_registers_;
}

ustl::list<Condition*>& UserThread::getJoinerCondList() {
  assert(user_process_->getThreadMapLock().isHeldBy(currentThread));
  return joiner_cond_list_;
}

Condition &UserThread::getRetvalCondition() {
  assert(user_process_->getThreadMapLock().isHeldBy(currentThread));
  return retval_ready_;
}

UserThread *UserThread::getThreadToJoin() {
  return thread_to_join_;
}

void UserThread::setThreadToJoin(UserThread *joiner) {
  thread_to_join_ = joiner;
}

UserProcess *UserThread::getProcessToWaitOn() {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  return process_to_wait_on_;
}

void UserThread::setProcessToWaitOn(UserProcess* process) {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  process_to_wait_on_ = process;
}

Condition &UserThread::getRetvalConditionWaitPid() {
  assert(ProcessRegistry::instance()->getProcessMapLock().isHeldBy(currentThread));
  debug(USERTHREAD, "address of the conditional %p\n", &retval_ready_waitpid_);
  return retval_ready_waitpid_;
}
