#include "UserThread.h"
#include "UserProcess.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"
#include "assert.h"
#include "ArchMemory.h"

UserThread::UserThread(UserProcess* user_process, void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr* attr, uint32 terminal_number) :
            Thread(user_process->getFsInfo(), user_process->getFilename(), Thread::USER_THREAD, user_process->generateNextTid(), user_process->getLoader()),
            user_process_(user_process), cancel_queued_(false),
            cancel_state_(CancelState::CANCEL_ENABLE), cancel_state_lock_("UserThread::cancel_state_"),
            cancel_type_(CancelType::CANCEL_DEFERRED), cancel_type_lock_("UserThread::cancel_type_"),
            detached_(false), detached_lock_("UserThread::detached_")
{
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    if (attr)
      applyCreationAttributes(attr);

    createUserRegistersAndStack();
    initializeStartRoutineRegisters(start_routine, arg, pthread_wrapper);

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));

    debug(USERTHREAD, "Stack-Pointer of new Thread: %zx\n" ,user_registers_->rsp);
    debug(USERTHREAD, "ctor: Done loading %s\n", name_.c_str());

    switch_to_userspace_ = 1;
}

UserThread::UserThread(UserThread &parent_thread, UserProcess *child_process) :
    Thread(parent_thread, child_process),
    user_process_(child_process), stack_virtual_page_(parent_thread.stack_virtual_page_), cancel_queued_(false),
    cancel_state_(CancelState::CANCEL_ENABLE), cancel_state_lock_(parent_thread.cancel_state_lock_.getName()),
    cancel_type_(CancelType::CANCEL_DEFERRED), cancel_type_lock_(parent_thread.cancel_type_lock_.getName()),
    detached_(false), detached_lock_(parent_thread.detached_lock_.getName())
{
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    copyUserRegistersAndStack(&parent_thread);
}

UserThread::~UserThread() {

  debug(USERTHREAD, "UserThread::~UserThread of Thread %ld. Number of active threads: %zu. No active threads: %d\n",
        getTID(), user_process_->getActiveThreads(), user_process_->hasFinished());

  user_process_->decreaseActiveThreads();

  if (user_process_->hasFinished()) {
    delete user_process_;
    user_process_= nullptr;
  }
  // Some Contents moved to Pre-Destructor
}

UserThread::Info::Info(UserThread *thread) :
    thread_(thread), joiner_(nullptr), joiner_count(0), retval_(0), retval_lock_("UserThread::Info::retval_"),
    retval_ready_(&retval_lock_, "UserThread::Info::retval_ready_"){}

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
    assert(this->cancel_state_lock_.isHeldBy(currentThread) || "Accessing cancel state without locking it first!");
    return cancel_state_;
}

/**
 * Setter for the cancel state
 * @param cancelState New cancel state
 */
void UserThread::setCancelState(CancelState cancelState) {
    assert(this->cancel_state_lock_.isHeldBy(currentThread) || "Accessing cancel state without locking it first!");
    cancel_state_ = cancelState;
}

/**
 * Getter for the cancel type
 * @return Current cancel type
 */
CancelType UserThread::getCancelType() const {
    assert(this->cancel_type_lock_.isHeldBy(currentThread) || "Accessing cancel type without locking it first!");
    return cancel_type_;
}

/**
 * Setter for the cancel type
 * @param cancelType New cancel type
 */
void UserThread::setCancelType(CancelType cancelType) {
    assert(this->cancel_type_lock_.isHeldBy(currentThread) || "Accessing cancel type without locking it first!");
    cancel_type_ = cancelType;
}

/**
 * Getter for the cancel state lock
 * @return reference to the cancel state lock
 */
Mutex &UserThread::getCancelStateLock() {
    return cancel_state_lock_;
}

/**
* Getter for the cancel type lock
* @return reference to the cancel type lock
*/
Mutex &UserThread::getCancelTypeLock() {
    return cancel_type_lock_;
}

void UserThread::preDestructor(){
  debug(USERTHREAD, "UserThread::Pre-Destructor of Thread %lu\n", this->getTID());
  user_process_->getVirtualPageLock().acquire();
  loader_->arch_memory_.unmapPage(stack_virtual_page_);
  user_process_->getVirtualPageLock().release();

  this->kill();
}

void UserThread::exit(size_t retval) {
  assert(currentThread == this && "You should not call exit on other threads");
  debug(USERTHREAD, "Thread %zu is exiting\n", currentThread->getTID());

  user_process_->getThreadMapLock().acquire();

  auto thread_info = user_process_->getThreadMap().at(getTID());
  thread_info->thread_ = nullptr;

  if (this->detached_)
  {
      debug(USERTHREAD, "Broadcast to wake up the waiting threads");
      thread_info->retval_lock_.acquire();
      thread_info->retval_ready_.broadcast();
      thread_info->retval_lock_.release();
  }
  else if (thread_info->joiner_count == 0 && !thread_info->joiner_)
  {
    debug(USERTHREAD, "[%lu]Store return value in the dead thread map\n", this->getTID());

    thread_info->retval_lock_.acquire();
    user_process_->getDeadThreadMapLock().acquire();

    user_process_->getDeadThreadMap()[this->getTID()] = thread_info->retval_;

    user_process_->getDeadThreadMapLock().release();
    thread_info->retval_lock_.release();

    user_process_->deleteFromMap(this->getTID());
  }
  else
  {
    thread_info->retval_lock_.acquire();

      thread_info->retval_ = retval;
      thread_info->is_retval_ready_ = true;
    debug(USERTHREAD, "Return value %zu is available to join\n" , thread_info->retval_);

      thread_info->retval_ready_.broadcast();
      thread_info->retval_lock_.release();
  }

  user_process_->getThreadMapLock().release();
  this->preDestructor();

  assert(0 && "END OF PTHREAD EXIT - This should never happen");
}

bool UserThread::isDetached() const {
    return detached_;
}

void UserThread::setDetached(bool detached) {
    detached_ = detached;
}

Mutex &UserThread::getDetachedLock() {
  return detached_lock_;

}

size_t UserThread::getVirtualPage() const {
  return stack_virtual_page_;
}

void UserThread::createUserRegistersAndStack(){
  user_process_->getVirtualPageLock().acquire();
  // Virtual Page allocation should be discussed later (Problem if you reach thread limit and reset counter to 0)
  stack_virtual_page_ = user_process_->getRandomVPN();
  size_t stack_physical_page_ = PageManager::instance()->allocPPN();

  //debug(USERTHREAD, "VPN Generated: %zu of %zu Pages\n" ,stack_virtual_page_, (USER_BREAK / PAGE_SIZE));
  bool vpn_mapped = loader_->arch_memory_.mapPage(stack_virtual_page_, stack_physical_page_, 1);

  assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");


  ArchThreads::createUserRegisters(user_registers_, loader_->getEntryFunction(),
                                   getUserStackStartPointer(), getKernelStackStartPointer());


  ArchThreads::setAddressSpace(this, loader_->arch_memory_);

  user_process_->getVirtualPageLock().release();
}

void UserThread::copyUserRegistersAndStack(UserThread* parent_thread) {

  user_process_->getVirtualPageLock().acquire();

  stack_virtual_page_ = parent_thread->getVirtualPage();
  assert(!loader_->arch_memory_.isPageMapped(stack_virtual_page_));

  size_t stack_physical_page_ = PageManager::instance()->allocPPN();
  bool vpn_mapped = loader_->arch_memory_.mapPage(stack_virtual_page_, stack_physical_page_, 1);
  assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");

  ArchThreads::copyUserRegisters(user_registers_, parent_thread->user_registers_, getKernelStackStartPointer());
  ArchThreads::setAddressSpace(this, loader_->arch_memory_);

  uint64 parent_ppn = parent_thread->loader_->arch_memory_.resolveMapping(parent_thread->stack_virtual_page_).page_ppn;
  memcpy((void*)ArchMemory::getIdentAddressOfPPN(stack_physical_page_), (void*)ArchMemory::getIdentAddressOfPPN(parent_ppn), PAGE_SIZE);

  user_process_->getVirtualPageLock().release();
}


void UserThread::initializeStartRoutineRegisters(void* start_routine, void* arg, void* pthread_wrapper) {

  //TODO: Check Arguments

  if (pthread_wrapper != 0) {
    ArchThreads::atomic_set(user_registers_->rip, (pointer) pthread_wrapper);
  }

  if (start_routine) {
    ArchThreads::atomic_set(user_registers_->rdi, (pointer) start_routine);
    ArchThreads::atomic_set(user_registers_->rsi, (pointer) arg);
  }
}

void UserThread::applyCreationAttributes(thread_creation_attr* attr)
{
    assert(attr);
    this->detached_ = attr->detach_state;
}

void* UserThread::getUserStackStartPointer() const {
  assert(user_process_->getVirtualPageLock().isHeldBy(currentThread));
  return (void*) (USER_BREAK - PAGE_SIZE * ((USER_BREAK / PAGE_SIZE) - stack_virtual_page_ - 1));
}