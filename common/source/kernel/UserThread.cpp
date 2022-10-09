#include "UserThread.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"

UserThread::UserThread(const ustl::string& thread_name, FileSystemInfo* working_dir, UserProcess* user_process,
                       uint32 terminal_number, void* start_routine) :
    Thread(working_dir, thread_name, Thread::USER_THREAD){

    user_process_ = user_process;

    this->setTid(user_process->getThreadCounter());
    user_process_->setThreadCounter(user_process->getThreadCounter() + 1);

    loader_ = user_process_->getLoader();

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

    // TODO: check if the current thread is the last one, if yes, kill the process
    this->user_process_->getThreadMap().erase(this->getTID());
    debug(USERTHREAD, "Destructor of Thread %ld.\nTHREADMAP IS EMPTY: %ld\n", this->getTID(), this->user_process_->getThreadMap().empty());

    if (this->user_process_->getThreadMap().empty()){
      delete user_process_;
    }

}

void UserThread::Run() {
    debug(USERTHREAD, "Run: Fail-safe kernel panic - you probably have forgotten to set switch_to_userspace_ = 1\n");
    assert(false);
}

UserProcess* UserThread::getUserProcess() const {
  return user_process_;
}




