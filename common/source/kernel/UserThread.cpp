#include "UserThread.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "Loader.h"
#include "Console.h"
#include "offsets.h"
#include "assert.h"

UserThread::UserThread(const ustl::string& thread_name, FileSystemInfo* working_dir, UserProcess* user_process,
                       uint32 terminal_number) :
    Thread(working_dir, thread_name, Thread::USER_THREAD)
{
    user_process_ = user_process;
    assert((user_process_ != nullptr) && "A UserThread needs a process to associate with");

    loader_ = user_process_->getLoader();
    assert((loader_ != nullptr) && "A UserThread requiers a valid loader");

    size_t page_for_stack = PageManager::instance()->allocPPN();
    bool vpn_mapped = loader_->arch_memory_.mapPage(USER_BREAK / PAGE_SIZE - 1, page_for_stack, 1);
    assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");

    ArchThreads::createUserRegisters(user_registers_, loader_->getEntryFunction(), (void*) (USER_BREAK - sizeof(pointer)), getKernelStackStartPointer());
    ArchThreads::setAddressSpace(this, loader_->arch_memory_);

    debug(USERTHREAD, "ctor: Done loading %s\n", thread_name.c_str());

    if (main_console->getTerminal(terminal_number))
        setTerminal(main_console->getTerminal(terminal_number));

    switch_to_userspace_ = 1;
}

UserThread::~UserThread()
{
    debug(USERTHREAD, "UserThread::~UserThread: %s\n", name_.c_str());
    // TODO: check if the current thread is the last one, if yes, kill the process
    delete user_process_;
}

void UserThread::Run()
{
    debug(USERTHREAD, "Run: Fail-safe kernel panic - you probably have forgotten to set switch_to_userspace_ = 1\n");
    assert(false);
}




