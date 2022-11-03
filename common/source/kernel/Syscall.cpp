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
    debug(SYSCALL, "THREAD[%lu] Syscall %zd called with arguments %zd(=%zx) %zd(=%zx) %zd(=%zx) %zd(=%zx) %zd(=%zx)\n",
          currentThread->getTID(),syscall_number, arg1, arg1, arg2, arg2, arg3, arg3, arg4, arg4, arg5, arg5);
  }

  ((UserThread*)currentThread)->getCancelStateLock().acquire();
  if ( ((UserThread*)currentThread)->getCancelState() == CancelState::CANCEL_ENABLE &&
       ((UserThread*)currentThread)->isCancelQueued() )
  {
      ((UserThread*)currentThread)->getCancelStateLock().release();
      ((UserThread*)currentThread)->exit((size_t)-1);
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
    case sc_fork:
      return_value = fork();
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
      pthread_exit((size_t)arg1);
      assert(false); // we should not return
    case sc_pthread_join:
      return_value = pthread_join((size_t) arg1, (void**) arg2);
      break;
    case sc_pthread_detach:
      return_value = pthread_detach((size_t) arg1);
      break;
    case sc_execv:
      return_value = execv((const char*)arg1, (char* const *)arg2);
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
  auto current_process = ((UserThread*)currentThread)->getUserProcess();

  current_process->getIsExitingLock().acquire();
  current_process->setIsExiting(true);
  current_process->getIsExitingLock().release();
  debug(SYSCALL, "Syscall::EXIT: called, exit_code: %zd %zd\n", exit_code ,currentThread->getTID());


  current_process->clearThreads();
  pthread_exit(exit_code);
}

size_t Syscall::fork()
{
  UserProcess* parent_process = ((UserThread*)currentThread)->getUserProcess();
  size_t child_process_id = ProcessRegistry::instance()->forkProcess(parent_process);

  // TODO: remove as assert later, the fork sould be allowed to fail, i think
  assert(child_process_id != -1U && "Fork failed, -1 returned as pid of the child process"); // child process id should be -1 to indicate that fork has failed

  return child_process_id;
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
size_t Syscall::pthread_create(size_t* thread, size_t* attr __attribute__((unused)), void* start_routine, void* arg __attribute__((unused)), void* pthread_wrapper)
{
  auto current_process = ((UserThread*)currentThread)->getUserProcess();
  current_process->getIsExitingLock().acquire();
  if (current_process->isExiting()){
    return -1;
  }
  current_process->getIsExitingLock().release();

  if (thread && (pointer)thread <= USER_BREAK) {
    *thread = *thread;
  }

  if (attr && (pointer)attr <= USER_BREAK) {
    *attr = *attr;
  }

  if (start_routine && (pointer)start_routine <= USER_BREAK) {
    *(size_t*)start_routine = *(size_t*)start_routine;
  }

//  if (arg && (pointer)arg <= USER_BREAK) {
//    *(size_t*)arg = *(size_t*)arg;
//  }
//
//  if (pthread_wrapper && (pointer)pthread_wrapper <= USER_BREAK) {
//    *(size_t*)pthread_wrapper = *(size_t*)pthread_wrapper;
//  }

  UserThread* new_thread;
  thread_creation_attr* attr_copy = (thread_creation_attr*)attr;
  // TODO: Check arguments for correctness

  if (attr) {
      if ((pointer) attr_copy > USER_BREAK || !current_process->getLoader()->arch_memory_.checkAddressValid((pointer) attr_copy)) {
          return -1;
      }
  }
  new_thread = current_process->createUserThread(start_routine, arg, pthread_wrapper, attr_copy);

  Scheduler::instance()->addNewThread(new_thread);

  if (thread && (pointer) thread <= USER_BREAK)
  {
    *thread = new_thread->getTID();
  }

  current_process->getIsExitingLock().acquire();

  if (current_process->isExiting()){
    new_thread->getCancelTypeLock().acquire();
    new_thread->setCancelType(CancelType::CANCEL_ASYNCHRONOUS);
    new_thread->getCancelTypeLock().release();

    new_thread->getCancelStateLock().acquire();
    new_thread->setCancelState(CancelState::CANCEL_ENABLE);
    new_thread->getCancelStateLock().release();

    new_thread->requestCancellation();
  }

  current_process->getIsExitingLock().release();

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

    ScopeLock map_lock(current_process->getThreadMapLock());
    auto cancel_thread = current_process->getUserThread(thread);

    if (cancel_thread)
    {
        cancel_thread->requestCancellation();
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
    if (oldstate && (pointer) oldstate <= USER_BREAK) {
      *oldstate = *oldstate;
    }

    debug(PTHREAD, "Setting cancel state to %ld\n", state);

    if((pointer)oldstate > USER_BREAK)
    {
        return -1;
    }

    auto currentUserThread = ((UserThread*)currentThread);

    if ((CancelState(state) == CancelState::CANCEL_ENABLE || CancelState(state) == CancelState::CANCEL_DISABLE))
    {
        ScopeLock lock(currentUserThread->getCancelStateLock());
        if (oldstate && (pointer)oldstate <= USER_BREAK)
        {
            *oldstate = static_cast<size_t>(currentUserThread->getCancelState());
        }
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
    if (oldtype && (pointer) oldtype <= USER_BREAK) {
      *oldtype = *oldtype;
    }

    debug(PTHREAD, "Setting cancel type to %ld\n", type);

    auto currentUserThread = ((UserThread*)currentThread);

    if ((CancelType(type) == CancelType::CANCEL_DEFERRED || CancelType(type) == CancelType::CANCEL_ASYNCHRONOUS))
    {
        ScopeLock lock(currentUserThread->getCancelTypeLock());
        if (oldtype && (pointer)oldtype <= USER_BREAK)
        {
            *oldtype = static_cast<size_t>(currentUserThread->getCancelType());
        }
        currentUserThread->setCancelType(CancelType(type));
        return 0;
    }

    return -1;
}

void Syscall::pthread_exit(size_t retval)
{
  debug(SYSCALL, "[%zu] pthread exit called with %zu\n", ((UserThread*)currentThread)->getTID(), retval);
  ((UserThread*)currentThread)->exit(retval);
}

size_t Syscall::pthread_join(size_t thread, void **value_ptr)
{
  if (value_ptr && (pointer) value_ptr <= USER_BREAK) {
    *value_ptr = *value_ptr;
  }

  UserThread *current_thread = ((UserThread*)currentThread);
  UserThread *joinee_thread;

  UserThread::Info *current_thread_info;
  UserThread::Info *joinee_thread_info;
  UserThread::Info *backtrack_thread_info;

  UserProcess *current_process = current_thread->getUserProcess();
  size_t return_value = -1;

    // check if the thread is in the dead thread map
    current_process->getThreadMapLock().acquire();
    current_process->getDeadThreadMapLock().acquire();

    if (current_process->isInDeadThreadMap(thread))
    {
      debug(SYSCALL, "Thread %zu is in the dead thread map\n", thread);
      *value_ptr = (void*)current_process->getDeadThreadMap()[thread];
      current_process->deleteDeadThreadFromMap(thread);

      current_process->getDeadThreadMapLock().release();
      current_process->getThreadMapLock().release();
      return 0;
    }
    current_process->getDeadThreadMapLock().release();

    joinee_thread_info = current_process->getUserThreadInfo(thread);
    current_thread_info = current_process->getUserThreadInfo(currentThread->getTID());
    assert(joinee_thread_info && "joinee_thread_info zero");
    assert(current_thread_info && "current_thread_info zero");
    // check basic join error conditions
    if (!joinee_thread_info)
    {
      debug(SYSCALL, "joinee_thread id %zu is not in the thread map of the current process\n", thread);
      current_process->getThreadMapLock().release();
      return return_value;
    }

    joinee_thread_info->joiner_count_++;
    joinee_thread = joinee_thread_info->thread_;
    assert(joinee_thread && "Joinee thread should NOT be null, in that case it should have been in the dead thread map");

    if (currentThread->getTID() == thread)
    {
        debug(SYSCALL, "Deadlock: current thread %zu is attempting to join itself\n", thread);
        goto exit_before_join;
    }

    backtrack_thread_info = current_thread_info;
    while (backtrack_thread_info->joiner_) {
      assert(backtrack_thread_info->joiner_ && "backtrack joiner zero");
      if (backtrack_thread_info->joiner_ == joinee_thread) {
        debug(SYSCALL, "Deadlock: the join will create a loop dadlock\n");
        goto exit_before_join;
      }
      backtrack_thread_info = current_process->getThreadMap().at(backtrack_thread_info->joiner_->getTID());
    }

    // check if the thread is joinable
    joinee_thread->getDetachedLock().acquire();
    if (joinee_thread->isDetached())
    {
        debug(SYSCALL, "Trying to join a detached thread\n");
        joinee_thread->getDetachedLock().release();
        goto exit_before_join;
    }
    joinee_thread->getDetachedLock().release();

    debug(SYSCALL, "%p is trying to join %p\n", currentThread, joinee_thread);
    if (!joinee_thread_info->joiner_ )
      joinee_thread_info->joiner_ = (UserThread*)currentThread;

    assert(joinee_thread_info && "joinee_thread_info before wait zero");
    if(!joinee_thread_info->is_retval_ready_)
    {
      joinee_thread_info->retval_ready_.wait();
    }

    if(!joinee_thread_info->is_retval_ready_ && joinee_thread->isDetached()) // thread was detached
    {
      debug(SYSCALL, "The joinee thread %zu has been detached\n", joinee_thread->getTID());
      goto exit_after_join;
    }

    if(joinee_thread_info->joiner_ != (UserThread*)currentThread)
    {
      debug(SYSCALL, "There is already a thread that is attempting to join the joinee_thread\n");
      goto exit_after_join;
    }

    assert(joinee_thread_info && "joinee_thread_info zero before retval");
    debug(SYSCALL, "Retval would be written now %zu\n", joinee_thread_info->retval_);
    if (value_ptr && (pointer) value_ptr <= USER_BREAK) {
      assert(value_ptr && "value pointer zero");
      *value_ptr = (void *) joinee_thread_info->retval_;
    }
    return_value = 0;
    goto exit_after_join;

exit_before_join:
    joinee_thread_info->joiner_count_--;
    current_process->getThreadMapLock().release();
    return return_value;

exit_after_join:
  joinee_thread_info->joiner_count_--;
  if(joinee_thread_info->joiner_count_ == 0)
  {
    debug(SYSCALL, "All threads wanting to join have exited\n");
    current_process->deleteFromMap(thread);
  }
  current_process->getThreadMapLock().release();
  return return_value;
}

size_t Syscall::pthread_detach(size_t thread_id) {
    auto current_process = ((UserThread*)currentThread)->getUserProcess();

    current_process->getThreadMapLock().acquire();
    auto detach_thread = current_process->getUserThreadInfo(thread_id)->thread_;
    current_process->getThreadMapLock().release();

    detach_thread->getDetachedLock().acquire();
    if (detach_thread->isDetached())
    {
        debug(SYSCALL, "Error! Thread has already been detached!");
        goto error_exit;
    }

    detach_thread->setDetached(true);
    detach_thread->getDetachedLock().release();
    return 0;

    error_exit:
        detach_thread->getDetachedLock().release();
        return -1;
}

int Syscall::execv(const char* path, char *const argv[] __attribute__((unused))){
    debug(SYSCALL, "EXECV starting\n");

    auto current_process = ((UserThread*)currentThread)->getUserProcess();
    ustl::string local_path;
    ustl::string temp_arg;
    ustl::list<ustl::string> arglist;
    size_t bytecount = 0;
    size_t i = 0;
    size_t j = 0;
    size_t argc = 0;
    size_t page_for_stack = 0;
    size_t virtual_page = 0;
    bool vpn_mapped = false;
    void* page_start = nullptr;
    char** pointer_array_addr = 0;
    char* string_addr = 0;

    if ((path == nullptr) || (pointer)path > USER_BREAK){
      return -1;
    }

    //Checking every single address of the path
    for (i = 0; path[i] != '\0'; i++){
      if ((pointer)&path[i] >= USER_BREAK || &path[i] == nullptr){
        return -1;
      }
      local_path.push_back(path[i]);
    }

    auto new_fd = (VfsSyscall::open(local_path, O_RDONLY));
    Loader* new_loader = nullptr;

    if (new_fd >= 0){
      new_loader = Loader::createLoader(new_fd);
    }

    if (!new_loader)
    {
      debug(SYSCALL, "Error in execv: loading failed.\n");
      return -1;
    }

    //Checks for argv
    if (argv == nullptr) {
      goto afterArg;
    }

    //Checking every single address of every argument
    for (i = 0; argv[i]; i++){
      temp_arg = "";
      if ((pointer)&argv[i][0] > USER_BREAK || &argv[i][0] == nullptr){
        delete new_loader;
        new_loader = nullptr;
        debug(USERPROCESS, "Deleted loader\n");

        if (new_fd > 0)
          VfsSyscall::close(new_fd);
        return -1;
      }
      for (j = 0; argv[i][j] != '\0'; j++, bytecount++){
        if ((pointer)&argv[i][j] > USER_BREAK || &argv[i][j] == nullptr || (pointer)&argv[i][j] > USER_BREAK || &argv[i][j] == nullptr || bytecount > PAGE_SIZE){
          delete new_loader;
          new_loader = nullptr;
          debug(USERPROCESS, "Deleted loader\n");

          if (new_fd > 0)
            VfsSyscall::close(new_fd);
          return -1;
        }
        temp_arg.push_back(argv[i][j]);
      }
      debug(SYSCALL, "Temp arg %s Address %p I = %lu\n", temp_arg.c_str(), argv[i], i);
      arglist.insert(arglist.end(), temp_arg);
    }

    argc = i;

    //TODO: Map a page for the arguments here (or use the reserved one if we have one)
    current_process->getVirtualPageLock().acquire();
    page_for_stack = PageManager::instance()->allocPPN();

    virtual_page = current_process->getRandomVPN();
    vpn_mapped = new_loader->arch_memory_.mapPage(virtual_page, page_for_stack, 1);
    assert(vpn_mapped && "Virtual page was already mapped!");
    page_start = (void*) (USER_BREAK - PAGE_SIZE * ((USER_BREAK / PAGE_SIZE) - virtual_page - 1));
    current_process->getVirtualPageLock().release();
    debug(SYSCALL, "Page start %p Bytecount %lu\n", page_start, bytecount);

afterArg:
    //Get old Resources which need to be cleared later
    Loader* old_loader = current_process->getLoader();
    size_t old_page = ((UserThread*)currentThread)->getVirtualPage();
    int32 old_fd = current_process->getFd();
    ArchThreadRegisters* old_user_registers = currentThread->user_registers_;

    //killing running threads
    current_process->clearThreads();

    //wait for threads to be killed
    while (current_process->getActiveThreadCount() > 1);

    //Setting new values (Process & Thread)
    current_process->setFilename(local_path);
    current_process->setFd(new_fd);
    current_process->setLoader(new_loader);
    currentThread->loader_ = current_process->getLoader();
    ((UserThread *) currentThread)->createUserRegistersAndStack();

    //Going to the lowest address of the page (divided by 8 cause char** is 8 bytes)
    pointer_array_addr = (char**)page_start - (PAGE_SIZE/8);
    //Leaving space for the pointers to the strings + 1 Null pointer
    string_addr = (char*)pointer_array_addr +  sizeof(char*) * (argc + 1);

    if (argc > 0){
      for (auto arg : arglist){
        *pointer_array_addr = string_addr;
        memcpy(string_addr, arg.c_str(), arg.length() + 1);
        pointer_array_addr++;
        string_addr = string_addr + arg.length() + 1;
      }
      //Setting last pointer to zero
      *pointer_array_addr = 0;
    }

    if (argc > 0 && bytecount <= PAGE_SIZE){
      ArchThreads::atomic_set(currentThread->user_registers_->rdi, (pointer) argc);
      ArchThreads::atomic_set(currentThread->user_registers_->rsi, (pointer) page_start - PAGE_SIZE);
    }

    //Clear Resources which are not needed anymore
    if (old_fd > 0)
      VfsSyscall::close(old_fd);

    delete old_user_registers;
    old_user_registers = 0;
    old_loader->arch_memory_.unmapPage(old_page);
    delete old_loader;
    old_loader = 0;


    debug(SYSCALL, "END of exec %p\n", currentThread->loader_->getEntryFunction());
    return 0;
}