#include "PageFaultHandler.h"
#include "kprintf.h"
#include "Thread.h"
#include "ArchInterrupts.h"
#include "offsets.h"
#include "Scheduler.h"
#include "Loader.h"
#include "Syscall.h"
#include "ArchThreads.h"
#include "UserThread.h"
#include "UserProcess.h"

extern "C" void arch_contextSwitch();

const size_t PageFaultHandler::null_reference_check_border_ = PAGE_SIZE;

inline PageFaultHandler::PageFaultType PageFaultHandler::checkPageFaultIsValid(size_t address, bool user,
                                                    bool present, bool writing,
                                                    bool switch_to_us)
{
  assert((user == switch_to_us) && "Thread is in user mode even though is should not be.");
  assert(!(address < USER_BREAK && currentThread->loader_ == 0) && "Thread accesses the user space, but has no loader.");
  assert(!(user && currentThread->user_registers_ == 0) && "Thread is in user mode, but has no valid registers.");

  ArchMemoryMapping mapping = ArchMemory::resolveMapping(currentThread->loader_->arch_memory_.page_map_level_4_, address / PAGE_SIZE);

  if(address < null_reference_check_border_)
  {
    debug(PAGEFAULT, "Maybe you are dereferencing a null-pointer.\n");
  }
  else if(!user && address >= USER_BREAK)
  {
    debug(PAGEFAULT, "You are accessing an invalid kernel address.\n");
  }
  else if(user && address >= USER_BREAK)
  {
    debug(PAGEFAULT, "You are accessing a kernel address in user-mode.\n");
  }
  else if(present && !writing)
  {
    debug(PAGEFAULT, "You got a pagefault even though the address is mapped.\n");
  } else if (!(mapping.pt == nullptr || mapping.pt[mapping.pti].cow == 0)){
    return COPY_ON_WRITE;
  } else if(mapping.pt != nullptr && !mapping.pt[mapping.pti].writeable &&
           ((UserThread*)currentThread)->getUserProcess()->getSharedVpns().count(address / PAGE_SIZE)){
    UserProcess::shared_vpn prot = (((UserThread*)currentThread)->getUserProcess()->getSharedVpns()[address / PAGE_SIZE]);
    if(prot.executable == 0 && prot.readable == 0 && prot.writeable == 0){
      return SHARED_PROT_NONE;
    } else if(!prot.writeable){
      return SHARED_NOT_WRITEABLE;
    } else {
      return VALID;
    }
  }
  else
  {
    // everything seems to be okay
    return VALID;
  }
  return INVALID;
}

inline void PageFaultHandler::handlePageFault(size_t address, bool user,
                                          bool present, bool writing,
                                          bool fetch, bool switch_to_us)
{
  if (PAGEFAULT & OUTPUT_ENABLED)
    kprintfd("\n");
  debug(PAGEFAULT, "Address: %18zx - Thread %zu: %s (%p)\n",
        address, currentThread->getTID(), currentThread->getName(), currentThread);
  debug(PAGEFAULT, "Flags: %spresent, %s-mode, %s, %s-fetch, switch to userspace: %1d\n",
        present ? "    " : "not ",
        user ? "  user" : "kernel",
        writing ? "writing" : "reading",
        fetch ? "instruction" : "    operand",
        switch_to_us);

  ArchThreads::printThreadRegisters(currentThread, false);

  switch(checkPageFaultIsValid(address, user,present, writing, switch_to_us)){
    case VALID:
      currentThread->loader_->arch_memory_.getArchMemoryLock().acquire();
      currentThread->loader_->loadPage(address);
      currentThread->loader_->arch_memory_.getArchMemoryLock().release();
      break;

    case COPY_ON_WRITE:
      currentThread->loader_->arch_memory_.getArchMemoryLock().acquire();
      currentThread->loader_->arch_memory_.handleCOW(address);
      currentThread->loader_->arch_memory_.getArchMemoryLock().release();
      break;

    case SHARED_NOT_WRITEABLE:
      debug(PAGEFAULT, "You can't write on this page, probably PROT_WRITE is not set\n");
      if (currentThread->loader_) {
        Syscall::exit(1000);
      }
      break;
    case SHARED_PROT_NONE:
      debug(PAGEFAULT, "You got a pagefault on a PROT_NONE page, this should not allowed!\n");
      if (currentThread->loader_) {
        Syscall::exit(1001);
      }
      break;
    case INVALID:
    default:
      // the page-fault seems to be faulty, print out the thread stack traces
      ArchThreads::printThreadRegisters(currentThread, true);
      currentThread->printBacktrace(true);
      if (currentThread->loader_) {
        Syscall::exit(9999);
      }
      else
        currentThread->kill();
      break;
  }

  debug(PAGEFAULT, "Page fault handling finished for Address: %18zx.\n", address);
}

void PageFaultHandler::enterPageFault(size_t address, bool user,
                                      bool present, bool writing,
                                      bool fetch)
{
  assert(currentThread && "You have a pagefault, but no current thread");
  //save previous state on stack of currentThread
  uint32 saved_switch_to_userspace = currentThread->switch_to_userspace_;

  currentThread->switch_to_userspace_ = 0;
  currentThreadRegisters = currentThread->kernel_registers_;
  ArchInterrupts::enableInterrupts();

  handlePageFault(address, user, present, writing, fetch, saved_switch_to_userspace);

  ArchInterrupts::disableInterrupts();
  currentThread->switch_to_userspace_ = saved_switch_to_userspace;
  if (currentThread->switch_to_userspace_)
    currentThreadRegisters = currentThread->user_registers_;
}
