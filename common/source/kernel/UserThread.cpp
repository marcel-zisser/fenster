#include "UserThread.h"
#include "UserProcess.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"
#include "assert.h"

UserThread::UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo* working_dir, UserProcess* user_process,
                       void* start_routine, void* arg, void* pthread_wrapper, uint32 terminal_number) :
            Thread(working_dir, thread_name, Thread::USER_THREAD, tid), joiner_(nullptr), cancel_queued_(false),
            cancel_state_(CancelState::CANCEL_ENABLE), cancel_state_lock_("UserThread::cancel_state_"),
            cancel_type_(CancelType::CANCEL_DEFERRED), cancel_type_lock_("UserThread::cancel_type_")
{
    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");

    loader_ = user_process_->getLoader();
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    this->initStackMemory();

    this->setThreadRegisters(start_routine, arg, pthread_wrapper);

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));

    debug(USERTHREAD, "Stack-Pointer of new Thread: %zx\n" ,user_registers_->rsp);
    debug(USERTHREAD, "ctor: Done loading %s\n", thread_name.c_str());
    switch_to_userspace_ = 1;
}

UserThread::~UserThread() {

  debug(USERTHREAD, "UserThread::~UserThread of Thread %ld. No active threads: %d\n", this->getTID(),
        this->user_process_->hasFinished());

  if (user_process_->hasFinished()) {
    delete user_process_;
  }
  // Some Contents moved to Pre-Destructor
}

bool UserThread::setJoiner(UserThread *joiner)
{
    assert(joiner && "You are trying to set joiner to nullptr");

    if (joiner_ != nullptr)
        return false;

    joiner_ = joiner;
    return true;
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
    return cancel_state_;
}

/**
 * Setter for the cancel state
 * @param cancelState New cancel state
 */
void UserThread::setCancelState(CancelState cancelState) {
    cancel_state_ = cancelState;
}

/**
 * Getter for the cancel type
 * @return Current cancel type
 */
CancelType UserThread::getCancelType() const {
    return cancel_type_;
}

/**
 * Setter for the cancel type
 * @param cancelType New cancel type
 */
void UserThread::setCancelType(CancelType cancelType) {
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
  debug(USERTHREAD, "UserThread::Pre-Destructor\n");

  user_process_->getVirtualPageLock().acquire();
  loader_->arch_memory_.unmapPage(virtual_page_);
  user_process_->getVirtualPageLock().release();
  user_process_->decreaseActiveThreads();


  this->kill();
}

void UserThread::exit(size_t* retval) {
  assert(currentThread == this && "You should not call exit on other threads");

  user_process_->getThreadMapLock().acquire();
  auto thread_info = user_process_->getThreadMap().at(getTID());

  thread_info->second = retval;
  thread_info->first = nullptr;

  //debug(USERTHREAD, "Thread wrote into map: %p %ln\n" , &thread_info->second, thread_info->second);
  user_process_->getThreadMapLock().release();
  if (joiner_)
  {
    debug(USERTHREAD, "joiner: %p\n" , joiner_);
    //TODO: Maybe a place for giving the cond. variable a signal
  }
  debug(USERTHREAD, "Calling Pre-Destructor\n");
  this->preDestructor();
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

  if (pthread_wrapper != 0){
    ArchThreads::atomic_set(user_registers_->rip, (pointer)pthread_wrapper);
  }

  if (start_routine){
    ArchThreads::atomic_set(user_registers_->rdi, (pointer)start_routine);
    ArchThreads::atomic_set(user_registers_->rsi, (pointer)arg);
  }

}