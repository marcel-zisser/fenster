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
            cancel_state_(CancelState::CANCEL_ENABLE), cancel_type_(CancelType::CANCEL_DEFERRED), cancel_queued_(false)
{
                       void* start_routine, uint32 terminal_number) :
    Thread(working_dir, thread_name, Thread::USER_THREAD, tid), joiner_(nullptr) {

    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");

    loader_ = user_process_->getLoader();
    assert((loader_ != nullptr) && "A UserThread requires a valid loader");

    size_t page_for_stack = PageManager::instance()->allocPPN();

    // Virtual Page allocation should be discussed later (Problem if you reach thread limit and reset counter to 0)
    size_t virtual_page = (USER_BREAK / PAGE_SIZE - 1) - (getTID() - user_process->getPid());
    bool vpn_mapped = loader_->arch_memory_.mapPage(virtual_page, page_for_stack, 1);
    assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");

    if (pthread_wrapper == 0){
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

UserThread::~UserThread() {
  debug(USERTHREAD, "UserThread::~UserThread: %s\n", name_.c_str());

  user_process_->getThreadMapLock().acquire();
  user_process_->getThreadMap().erase(getTID());
  user_process_->decreaseThreadCounter();
  debug(USERTHREAD, "Destructor of Thread %ld. THREADMAP IS EMPTY: %d\n", this->getTID(),
        this->user_process_->getThreadMap().empty());

  if (user_process_->hasFinished()) {
    user_process_->getThreadMapLock().release();
    delete user_process_;
  } else {
    user_process_->getThreadMapLock().release();
  }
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

void UserThread::requestCancellation() {
    if (cancel_state_ == CancelState::CANCEL_DISABLE)
    {
        this->cancel_queued_ = true;
    }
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

void UserThread::exit(size_t retval) {
  assert(currentThread == this && "You should not call exit on other threads");

  auto thread_info = user_process_->getThreadMap().at(getTID());

  thread_info->second = retval;
  thread_info->first = nullptr;

  if (joiner_)
  {
    joiner_->setState(Running);
  }

  this->kill();
}




