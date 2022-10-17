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
            Thread(working_dir, thread_name, Thread::USER_THREAD, tid),
            joiner_(nullptr), joiner_lock_("UserThread::joiner_"), cancel_queued_(false),
            cancel_state_(CancelState::CANCEL_ENABLE), cancel_state_lock_("UserThread::cancel_state_"),
            cancel_type_(CancelType::CANCEL_DEFERRED), cancel_type_lock_("UserThread::cancel_type_")
{
    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");

    loader_ = user_process_->getLoader();
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    size_t page_for_stack = PageManager::instance()->allocPPN();

    // Virtual Page allocation should be discussed later (Problem if you reach thread limit and reset counter to 0)
    size_t virtual_page = (USER_BREAK / PAGE_SIZE - 1) - (getTID() - user_process->getPid());
    bool vpn_mapped = loader_->arch_memory_.mapPage(virtual_page, page_for_stack, 1);
    assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");

    if (pthread_wrapper == nullptr){
        pthread_wrapper = loader_->getEntryFunction();
    }

    ArchThreads::createUserRegisters(user_registers_, pthread_wrapper,
                                     (void*) (USER_BREAK - PAGE_SIZE * (getTID() - user_process->getPid())),
                                     getKernelStackStartPointer());

    ArchThreads::setAddressSpace(this, loader_->arch_memory_);


    if (start_routine){
      ArchThreads::atomic_set(user_registers_->rdi, (pointer)start_routine);
      ArchThreads::atomic_set(user_registers_->rsi, (pointer)arg);
    }

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));
    debug(USERTHREAD, "Stack-Pointer of new Thread: %zx\n" ,user_registers_->rsp);
    debug(USERTHREAD, "ctor: Done loading %s\n", thread_name.c_str());
    switch_to_userspace_ = 1;
}

UserThread::UserThread(UserThread &user_thread, UserProcess *user_process) :
            Thread(user_process->getFsInfo(), user_thread.name_, Thread::USER_THREAD, user_process->generateNextTid()),
            joiner_(nullptr), joiner_lock_("UserThread::joiner_"), cancel_queued_(false),
            cancel_state_(CancelState::CANCEL_ENABLE), cancel_state_lock_("UserThread::cancel_state_"),
            cancel_type_(CancelType::CANCEL_DEFERRED), cancel_type_lock_("UserThread::cancel_type_") {

    loader_ = user_process->getLoader();
    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a child process to associate with");

    // TODO: initialize loader using child process

}

UserThread::~UserThread() {
  debug(USERTHREAD, "UserThread::~UserThread: %s\n", name_.c_str());

  //TODO: find a spot where and when to erase a certain pair from the map

  //user_process_->getThreadMap().erase(getTID());
  user_process_->decreaseThreadCounter();
  debug(USERTHREAD, "Destructor of Thread %ld. No active threads: %d\n", this->getTID(),
        this->user_process_->hasFinished());

  if (user_process_->hasFinished()) {
    delete user_process_;
  } else {
  }
}

UserThread::Info::Info(UserThread *thread) :
    thread_(thread), thread_pointer_lock_("UserThread::Info::thread_pointer_"),
    retval_(0), retval_lock_("UserThread::Info::retval_"){}

bool UserThread::setJoiner(UserThread *joiner)
{
    assert(joiner && "You are trying to set joiner to nullptr");

    joiner_lock_.acquire();
    if (joiner_ != nullptr)
    {
        joiner_lock_.release();
        return false;
    }
    joiner_ = joiner;
    joiner_lock_.release();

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

void UserThread::exit(size_t retval) {
  assert(currentThread == this && "You should not call exit on other threads");

  user_process_->getThreadMapLock().acquire();
  auto thread_info = user_process_->getThreadMap().at(getTID());
  user_process_->getThreadMapLock().release();

  thread_info->thread_pointer_lock_.acquire();
  thread_info->thread_ = nullptr;

  thread_info->retval_lock_.acquire();
  thread_info->retval_ = retval;
  debug(USERTHREAD, "Thread %zu wrote into map %zu\n" , getTID(), thread_info->retval_);

  thread_info->retval_lock_.release();

  thread_info->thread_pointer_lock_.release();


  kill();
}

UserThread *UserThread::getJoiner() {

    ScopeLock lock(joiner_lock_);
    return joiner_;
}

