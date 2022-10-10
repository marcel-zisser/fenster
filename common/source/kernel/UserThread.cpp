#include "UserThread.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"
#include "assert.h"

UserThread::UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo* working_dir, UserProcess* user_process,
                       void* start_routine, uint32 terminal_number) :
        Thread(working_dir, thread_name, Thread::USER_THREAD, tid),
        cancel_state_(CancelState::CANCEL_ENABLE), cancel_type_(CancelType::CANCEL_DEFERRED), cancel_queued_(false){

    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");

    loader_ = user_process_->getLoader();
    assert((loader_ != nullptr) && "A UserThread requiers a valid loader");

    size_t page_for_stack = PageManager::instance()->allocPPN();

    // Virtual Page allocation should be discussed later (Problem if you reach thread limit and reset counter to 0)
    size_t virtual_page = (USER_BREAK / PAGE_SIZE - 1) - (getTID() - user_process->getPid());
    bool vpn_mapped = loader_->arch_memory_.mapPage(virtual_page, page_for_stack, 1);
    assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");

    if (start_routine == 0){
        start_routine = loader_->getEntryFunction();
    }

    ArchThreads::createUserRegisters(user_registers_, start_routine,
                                     (void*) (USER_BREAK - sizeof(pointer) * (getTID() - user_process->getPid() + 1)),
                                     getKernelStackStartPointer());

    ArchThreads::setAddressSpace(this, loader_->arch_memory_);

    debug(USERTHREAD, "ctor: Done loading %s\n", thread_name.c_str());

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));

    switch_to_userspace_ = 1;
}

UserThread::~UserThread() {
  debug(USERTHREAD, "UserThread::~UserThread: %s\n", name_.c_str());
  // TODO: check if the current thread is the last one, if yes, kill the process
  user_process_->getThreadMap().erase(getTID());
  debug(USERTHREAD, "Destructor of Thread %ld.\nTHREADMAP IS EMPTY: %d\n", this->getTID(),
        this->user_process_->getThreadMap().empty());

  if (user_process_->getThreadMap().empty()) {
    delete user_process_;
  }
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




