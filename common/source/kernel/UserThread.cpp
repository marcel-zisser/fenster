#include "UserThread.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"
#include "assert.h"

UserThread::UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo* working_dir, UserProcess* user_process,
                       void* start_routine, void* arg, void* pthread_wrapper, uint32 terminal_number) :
    Thread(working_dir, thread_name, Thread::USER_THREAD, tid){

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
                                     (void*) (USER_BREAK - sizeof(pointer) * (getTID() - user_process->getPid() + 1)),
                                     getKernelStackStartPointer());


    ArchThreads::setAddressSpace(this, loader_->arch_memory_);

    void* wrapper_arguments[2];
    wrapper_arguments[0] = start_routine;
    wrapper_arguments[1] = arg;

    if (start_routine && arg){
      ArchThreads::atomic_set(user_registers_->rdi, (pointer)wrapper_arguments);
      debug(USERTHREAD, "Register Value-check: %zx\n", user_registers_->rdi);
      debug(USERTHREAD, "StartRoutine Value-check: %zx\n", start_routine);
      debug(USERTHREAD, "Wrapper Value-check: %zx\n", pthread_wrapper);
    }

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));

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

  if (user_process_->getThreadMap().empty()) {
    user_process_->getThreadMapLock().release();
    delete user_process_;
  } else {
    user_process_->getThreadMapLock().release();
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




