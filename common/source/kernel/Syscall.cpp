#include "offsets.h"
#include "Syscall.h"
#include "syscall-definitions.h"
#include "Terminal.h"
#include "debug_bochs.h"
#include "VfsSyscall.h"
#include "UserProcess.h"
#include "ProcessRegistry.h"
#include "File.h"
#include "UserThread.h"
#include "Loader.h"
#include "ArchThreads.h"
#include "PageManager.h"


size_t Syscall::syscallException(size_t syscall_number, size_t arg1, size_t arg2, size_t arg3, size_t arg4, size_t arg5)
{
  size_t return_value = 0;

  if ((syscall_number != sc_sched_yield) && (syscall_number != sc_outline)) // no debug print because these might occur very often
  {
    debug(SYSCALL, "Syscall %zd called with arguments %zd(=%zx) %zd(=%zx) %zd(=%zx) %zd(=%zx) %zd(=%zx)\n",
          syscall_number, arg1, arg1, arg2, arg2, arg3, arg3, arg4, arg4, arg5, arg5);
  }

  ((UserThread*)currentThread)->getCancelStateLock().acquire();
  if ( ((UserThread*)currentThread)->getCancelState() == CancelState::CANCEL_ENABLE &&
       ((UserThread*)currentThread)->isCancelQueued() )
  {
      ((UserThread*)currentThread)->getCancelStateLock().release();
      ((UserThread*)currentThread)->exit((size_t*)-1);
  }
  ((UserThread*)currentThread)->getCancelStateLock().release();

  switch (syscall_number)
  {
    case sc_sched_yield:
      Scheduler::instance()->yield();
      break;
    case sc_createprocess:
      return_value = createprocess(arg1, arg2);
      break;
    case sc_exit:
      exit(arg1);
      break;
    case sc_write:
      return_value = write(arg1, arg2, arg3);
      break;
    case sc_read:
      return_value = read(arg1, arg2, arg3);
      break;
    case sc_open:
      return_value = open(arg1, arg2);
      break;
    case sc_close:
      return_value = close(arg1);
      break;
    case sc_outline:
      outline(arg1, arg2);
      break;
    case sc_trace:
      trace();
      break;
    case sc_pseudols:
      pseudols((const char*) arg1, (char*) arg2, arg3);
      break;
    case sc_pthread_create:
      return_value = pthread_create((size_t*)arg1, (size_t*)arg2, (void*)arg3, (void*)arg4, (void*)arg5);
      break;
    case sc_pthread_cancel:
      return_value = pthread_cancel(arg1);
      break;
    case sc_pthread_setcancelstate:
      return_value = pthread_setcancelstate(arg1, (size_t*)arg2);
      break;
    case sc_pthread_setcanceltype:
      return_value = pthread_setcanceltype(arg1, (size_t*)arg2);
      break;
    case sc_pthread_exit:
      pthread_exit((size_t*)arg1);
      assert(false); // we should not return
    case sc_pthread_join:
      return_value = pthread_join((size_t) arg1, (void**) arg2);
      break;
    case sc_execv:
      //return_value = execv((const char*)arg1, (char* const *)arg2);
      return -1;
      break;
    default:
      kprintf("Syscall::syscall_exception: Unimplemented Syscall Number %zd\n", syscall_number);
  }
  return return_value;
}

void Syscall::pseudols(const char *pathname, char *buffer, size_t size)
{
  if(buffer && ((size_t)buffer >= USER_BREAK || (size_t)buffer + size > USER_BREAK))
    return;
  if((size_t)pathname >= USER_BREAK)
    return;
  VfsSyscall::readdir(pathname, buffer, size);
}

void Syscall::exit(size_t exit_code)
{
  debug(SYSCALL, "Syscall::EXIT: called, exit_code: %zd\n", exit_code);
  currentThread->kill();
}

size_t Syscall::write(size_t fd, pointer buffer, size_t size)
{
  //WARNING: this might fail if Kernel PageFaults are not handled
  if ((buffer >= USER_BREAK) || (buffer + size > USER_BREAK))
  {
    return -1U;
  }

  size_t num_written = 0;

  if (fd == fd_stdout) //stdout
  {
    debug(SYSCALL, "Syscall::write: %.*s\n", (int)size, (char*) buffer);
    kprintf("%.*s", (int)size, (char*) buffer);
    num_written = size;
  }
  else
  {
    num_written = VfsSyscall::write(fd, (char*) buffer, size);
  }
  return num_written;
}

size_t Syscall::read(size_t fd, pointer buffer, size_t count)
{
  if ((buffer >= USER_BREAK) || (buffer + count > USER_BREAK))
  {
    return -1U;
  }

  size_t num_read = 0;

  if (fd == fd_stdin)
  {
    //this doesn't! terminate a string with \0, gotta do that yourself
    num_read = currentThread->getTerminal()->readLine((char*) buffer, count);
    debug(SYSCALL, "Syscall::read: %.*s\n", (int)num_read, (char*) buffer);
  }
  else
  {
    num_read = VfsSyscall::read(fd, (char*) buffer, count);
  }
  return num_read;
}

size_t Syscall::close(size_t fd)
{
  return VfsSyscall::close(fd);
}

size_t Syscall::open(size_t path, size_t flags)
{
  if (path >= USER_BREAK)
  {
    return -1U;
  }
  return VfsSyscall::open((char*) path, flags);
}

void Syscall::outline(size_t port, pointer text)
{
  //WARNING: this might fail if Kernel PageFaults are not handled
  if (text >= USER_BREAK)
  {
    return;
  }
  if (port == 0xe9) // debug port
  {
    writeLine2Bochs((const char*) text);
  }
}

size_t Syscall::createprocess(size_t path, size_t sleep)
{
  // THIS METHOD IS FOR TESTING PURPOSES ONLY!
  // AVOID USING IT AS SOON AS YOU HAVE AN ALTERNATIVE!

  // parameter check begin
  if (path >= USER_BREAK)
  {
    return -1U;
  }
  debug(SYSCALL, "Syscall::createprocess: path:%s sleep:%zd\n", (char*) path, sleep);
  ssize_t fd = VfsSyscall::open((const char*) path, O_RDONLY);
  if (fd == -1)
  {
    return -1U;
  }
  VfsSyscall::close(fd);
  // parameter check end

  size_t process_count = ProcessRegistry::instance()->processCount();
  ProcessRegistry::instance()->createProcess((const char*) path);
  if (sleep)
  {
    while (ProcessRegistry::instance()->processCount() > process_count) // please note that this will fail ;)
    {
      Scheduler::instance()->yield();
    }
  }
  return 0;
}

void Syscall::trace()
{
  currentThread->printBacktrace();
}

/**
 *
 * @param thread
 * @param attr
 * @param start_routine
 * @param arg
 * @return
 */
size_t Syscall::pthread_create(size_t* thread, const size_t* attr __attribute__((unused)), void* start_routine, void* arg __attribute__((unused)), void* pthread_wrapper)
{
  auto current_process = ((UserThread*)currentThread)->getUserProcess();
  // TODO: Check arguments for correctness

  auto new_thread = current_process->createNewUserThread(start_routine, arg, pthread_wrapper);
  Scheduler::instance()->addNewThread(new_thread);

  *thread = new_thread->getTID();

  return 0;
}

/**
 * Sends a cancellation request to a specific thread
 * @param thread Thread to be canceled
 * @return Zero on success. Non-zero error number on error
 */
size_t Syscall::pthread_cancel(size_t thread)
{
    auto current_process = ((UserThread*)currentThread)->getUserProcess();
    auto cancel_thread = current_process->getThreadMap()[thread];

    if (cancel_thread)
    {
        cancel_thread->first->requestCancellation();
        return 0;
    }

    return -1;
}

/**
 *
 * @param state New cancel state
 * @param oldstate Pointer to the location the old state should be saved to
 * @return Zero on success. Non-zero error number on error
 */
size_t Syscall::pthread_setcancelstate(size_t state, size_t* oldstate)
{
    debug(PTHREAD, "Setting cancel state to %d\n", state);

    if((pointer)oldstate > USER_BREAK)
    {
        return -1;
    }

    auto currentUserThread = ((UserThread*)currentThread);

    if ((CancelState(state) == CancelState::CANCEL_ENABLE || CancelState(state) == CancelState::CANCEL_DISABLE))
    {
        ScopeLock lock(currentUserThread->getCancelStateLock());
        *oldstate = static_cast<size_t>(currentUserThread->getCancelState());
        currentUserThread->setCancelState(CancelState(state));
        return 0;
    }

    return -1;
}

/**
 * Sets the cancel type of the current thread.
 * @param type New cancel type
 * @param oldtype pointer to the location the old type should be saved to
 * @return Zero on success. Non-zero error number on error
 */
size_t Syscall::pthread_setcanceltype(size_t type, size_t* oldtype)
{
    debug(PTHREAD, "Setting cancel type to %d\n", type);

    if((pointer)oldtype > USER_BREAK)
    {
        return -1;
    }

    auto currentUserThread = ((UserThread*)currentThread);

    if ((CancelType(type) == CancelType::CANCEL_DEFERRED || CancelType(type) == CancelType::CANCEL_ASYNCHRONOUS))
    {
        ScopeLock lock(currentUserThread->getCancelTypeLock());
        *oldtype = static_cast<size_t>(currentUserThread->getCancelState());
        currentUserThread->setCancelType(CancelType(type));
        return 0;
    }

    return -1;
}

void Syscall::pthread_exit( __attribute__((unused)) size_t* retval)
{
    ((UserThread*)currentThread)->exit(retval);
}

size_t Syscall::pthread_join(size_t thread, __attribute__((unused)) void **value_ptr)
{
    // Note: pthread_join should not be interruptable!!!

    auto current_process = ((UserThread*)currentThread)->getUserProcess();

    UserThread *joinee_thread = current_process->returnUserThreadIfInMap(thread);
    auto tid = joinee_thread->getTID();

    if (!joinee_thread)
    {
        debug(SYSCALL, "joinee_thread id is not in the thread map of the current process");
        return -1;
    }
    if (currentThread->getTID() == thread)
    {
        debug(SYSCALL, "Deadlock: current thread is attempting to join itself");
        return -1;
    }
    current_process->getThreadMapLock().acquire();
    if(current_process->getThreadMap().at(currentThread->getTID())->first->getJoiner() == joinee_thread)
    {
        current_process->getThreadMapLock().release();
        debug(SYSCALL, "Deadlock: joinee_thread is attempting to join the current thread");
        return -1;
    }
    if(current_process->getThreadMap().at(joinee_thread->getTID())->first->getJoiner() != nullptr)
    {
        current_process->getThreadMapLock().release();
        debug(SYSCALL, "There is already a thread that is attempting to join the joinee_thread");
        return -1;
    }
    current_process->getThreadMapLock().release();
    // TODO: check if joinee_thread is joinable

    //debug(SYSCALL, "Entering LOOP %p\n", current_process->getThreadMap().at(joinee_thread->getTID())->first);
    while(1)
    {
        current_process->getThreadMapLock().acquire();
        if (!current_process->getThreadMap().at(tid)->first){
          //debug(SYSCALL, "TEST\n");
          break;
        }
        current_process->getThreadMapLock().release();
        //debug(SYSCALL, "joinee_thread is not ready to be joined - it did not finish executing\n");
        //current_process->getThreadMap().at(joinee_thread->getTID())->first->setJoiner((UserThread*)currentThread);
        //currentThread->putToSleep();
    }

    debug(SYSCALL, "[JOIN]Retval %zu will be returned\n", (size_t)current_process->getThreadMap().at(tid)->second);
    *value_ptr = (void*)current_process->getThreadMap().at(tid)->second;
    current_process->deleteFromMap(tid);
    debug(SYSCALL, "[JOIN]Deletion checking retval %zu\n", (size_t)current_process->getThreadMap()[tid]->second);
    current_process->getThreadMapLock().release();
    return 0;

}

int Syscall::execv(const char* path, char *const argv[]){
    debug(SYSCALL, "[EXEC]Arguments received %s %s %s %s %s\n", path, argv[0], argv[1], argv[2], argv[3]);

    auto current_process = ((UserThread*)currentThread)->getUserProcess();
    //TODO: kill remaining threads and clean up


    current_process->setFilename(path);
    current_process->setFd((VfsSyscall::open(path, O_RDONLY)));

    Loader* old_loader = current_process->getLoader();
    current_process->setLoader(new Loader(current_process->getFd()));
    current_process->getLoader()->loadExecutableAndInitProcess();

    currentThread->loader_ = current_process->getLoader();
    size_t page_for_stack = PageManager::instance()->allocPPN();
    bool vpn_mapped = currentThread->loader_->arch_memory_.mapPage(((UserThread*)currentThread)->getVirtualPage(), page_for_stack, 1);
    assert(vpn_mapped && "Virtual page for stack was already mapped - this should never happen");
    ArchThreads::createUserRegisters(currentThread->user_registers_, currentThread->loader_->getEntryFunction(),
                                   (void*) (USER_BREAK - PAGE_SIZE * ((USER_BREAK / PAGE_SIZE) - ((UserThread*)currentThread)->getVirtualPage() - 1)),
                                   currentThread->getKernelStackStartPointer());


    ArchThreads::setAddressSpace(((UserThread*)currentThread), currentThread->loader_->arch_memory_);

    delete old_loader;

    //currentThread->switch_to_userspace_ = 1;
    //TODO: figure out if we should close old FD
    debug(SYSCALL, "END of exec %p\n", currentThread->loader_->getEntryFunction());
    return -1;
}