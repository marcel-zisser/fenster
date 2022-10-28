#include "UserThread.h"
#include "UserProcess.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"
#include "assert.h"

UserThread::UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo* working_dir, UserProcess* user_process,
                       void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr* attr, uint32 terminal_number) :
            Thread(working_dir, thread_name, Thread::USER_THREAD, tid), cancel_queued_(false),
            cancel_state_(CancelState::CANCEL_ENABLE), cancel_state_lock_("UserThread::cancel_state_"),
            cancel_type_(CancelType::CANCEL_DEFERRED), cancel_type_lock_("UserThread::cancel_type_"),
            detached_(false), detached_lock_("UserThread::detached_")
{
    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");

    loader_ = user_process_->getLoader();
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    if(attr)
    {
        applyCreationAttributes(attr);
    }

    this->initStackMemory();

    this->setThreadRegisters(start_routine, arg, pthread_wrapper);

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));

    debug(USERTHREAD, "Stack-Pointer of new Thread: %zx\n" ,user_registers_->rsp);

    user_process_->increaseActiveThreads();
    debug(USERTHREAD, "ctor: Done loading %s\n", thread_name.c_str());

    switch_to_userspace_ = 1;
}

UserThread::UserThread(UserThread &user_thread, UserProcess *user_process) :
            Thread(user_thread, user_process), virtual_page_(user_thread.virtual_page_),
            cancel_queued_(false), cancel_state_(CancelState::CANCEL_ENABLE),
            cancel_state_lock_("UserThread::cancel_state_"), cancel_type_(CancelType::CANCEL_DEFERRED),
            cancel_type_lock_("UserThread::cancel_type_"), detached_(false),
            detached_lock_("UserThread::detached_") {

    loader_ = user_process->getLoader();
    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a child process to associate with");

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
  loader_->arch_memory_.unmapPage(virtual_page_);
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
  return virtual_page_;
}

void UserThread::initStackMemory(){
  user_process_->getVirtualPageLock().acquire();
  size_t page_for_stack = PageManager::instance()->allocPPN();

  // Virtual Page allocation should be discussed later (Problem if you reach thread limit and reset counter to 0)

  virtual_page_ = user_process_->getRandomVPN();

  //debug(USERTHREAD, "VPN Generated: %zu of %zu Pages\n" ,virtual_page_, (USER_BREAK / PAGE_SIZE));
  bool vpn_mapped = loader_->arch_memory_.mapPage(virtual_page_, page_for_stack, 1);

  assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");


  ArchThreads::createUserRegisters(user_registers_, loader_->getEntryFunction(),
                                   (void*) (USER_BREAK - PAGE_SIZE * ((USER_BREAK / PAGE_SIZE) - virtual_page_ - 1)),
                                   getKernelStackStartPointer());


  ArchThreads::setAddressSpace(this, loader_->arch_memory_);

  user_process_->getVirtualPageLock().release();
}

void UserThread::setThreadRegisters(void* start_routine, void* arg, void* pthread_wrapper) {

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
    this->detached_ = attr->detach_state;
}