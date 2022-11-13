#include "offsets.h"
#include "Syscall.h"
#include "syscall-definitions.h"
#include "Terminal.h"
#include "debug_bochs.h"
#include "VfsSyscall.h"
#include "UserProcess.h"
#include "ProcessRegistry.h"
#include "File.h"
#include "Loader.h"
#include "ArchThreads.h"
#include "PageManager.h"
#include "Pipe.h"
#include "FileDescriptor.h"


size_t Syscall::syscallException(size_t syscall_number, size_t arg1, size_t arg2, size_t arg3, size_t arg4, size_t arg5)
{
  size_t return_value = 0;

  if ((syscall_number != sc_sched_yield) && (syscall_number != sc_outline)) // no debug print because these might occur very often
  {
    debug(SYSCALL, "THREAD[%lu] Syscall %zd called with arguments %zd(=%zx) %zd(=%zx) %zd(=%zx) %zd(=%zx) %zd(=%zx)\n",
          currentThread->getTID(),syscall_number, arg1, arg1, arg2, arg2, arg3, arg3, arg4, arg4, arg5, arg5);
  }

  auto current_user_thread = (UserThread*)currentThread;
  if (current_user_thread->isCanceledOnSyscall())
    pthread_exit((size_t)-1);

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
    case sc_sleep:
      sleep(arg1);
      break;
    case sc_usleep:
      usleep(arg1);
      break;
    case sc_clock:
      return_value = clock();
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
    case sc_waitpid:
      return_value = waitpid((size_t) arg1, (pointer) arg2, (size_t) arg3); // TODO: check if this casting is necessary
      break;
    case sc_getpid:
      return_value = getpid();
      break;
    case sc_pipe:
      return_value = pipe((int*) arg1);
      break;
    default:
      kprintf("Syscall::syscall_exception: Unimplemented Syscall Number %zd\n", syscall_number);
  }

  if (current_user_thread->isCanceledOnSyscall())
    pthread_exit((size_t)-1);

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
  debug(SYSCALL, "Syscall::EXIT: called, exit_code: %zd %zd\n", exit_code ,currentThread->getTID());

  current_process->processExit(exit_code);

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

size_t Syscall::write(size_t local_fd, pointer buffer, size_t size)
{
  //WARNING: this might fail if Kernel PageFaults are not handled
  if ((buffer >= USER_BREAK) || (buffer + size > USER_BREAK))
  {
    return -1U;
  }

  debug(SYSCALL, "local_fd: %zu", local_fd);
  size_t num_written = 0;

  if (local_fd == fd_stdout) //stdout
  {
    debug(SYSCALL, "Syscall::write: %.*s\n", (int)size, (char*) buffer);
    kprintf("%.*s", (int)size, (char*) buffer);
    num_written = size;
  }
  else if (!VfsSyscall::getFileDescriptor(fd))
  {
    num_written = ProcessRegistry::instance()->writeToPipe(local_fd, (char*) buffer, size);
  }
  else
  {
    UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();
    int32 global_fd = current_process->getGlobalFd(local_fd);
    debug(SYSCALL, "global_fd: %d\n", global_fd);
    if (global_fd == -1)
    {
      return -1U;
    }

    num_written = VfsSyscall::write(global_fd, (char*) buffer, size);
  }
  debug(SYSCALL, "num_written: %zu\n", num_written);
  return num_written;
}

size_t Syscall::read(size_t local_fd, pointer buffer, size_t count)
{
  if ((buffer >= USER_BREAK) || (buffer + count > USER_BREAK))
  {
    return -1U;
  }

  debug(SYSCALL, "local_fd: %zu", local_fd);
  size_t num_read = 0;

  if (local_fd == fd_stdin)
  {
    //this doesn't! terminate a string with \0, gotta do that yourself
    num_read = currentThread->getTerminal()->readLine((char*) buffer, count);
    debug(SYSCALL, "Syscall::read: %.*s\n", (int)num_read, (char*) buffer);
  }
  else if (!VfsSyscall::getFileDescriptor(fd))
  {
    num_read = ProcessRegistry::instance()->readFromPipe(fd, (char*) buffer, count);
  }
  else
  {
    UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();
    int32 global_fd = current_process->getGlobalFd(local_fd);
    debug(SYSCALL, "global_fd: %d\n", global_fd);

    if (global_fd == -1)
    {
      return -1U;
    }

    debug(SYSCALL, "num_read: %zu\n", num_read);
    num_read = VfsSyscall::read(global_fd, (char*) buffer, count);
  }

  return num_read;
}

size_t Syscall::close(size_t local_fd)
{
  // TODO: merge
//  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();
//  if (VfsSyscall::getFileDescriptor(fd))
//    return VfsSyscall::close(fd);
//  else
//    return current_process->closePipeFileDescriptor(fd);

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();
  int32 kernel_fd = current_process->deleteFromLocalFdMap(local_fd);
  return VfsSyscall::close(kernel_fd);
}

size_t Syscall::open(size_t path, size_t flags)
{
  if (path >= USER_BREAK)
  {
    return -1U;
  }

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  int32 kernel_fd = VfsSyscall::open((char*) path, flags);
  size_t local_fd = current_process->insertIntoLocalFdMap(kernel_fd);
  return local_fd;
}

size_t Syscall::pipe(int file_descriptor_array[2])
{
  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();
  if(file_descriptor_array && (pointer)file_descriptor_array <= USER_BREAK)
  {
    Pipe* pipe = ProcessRegistry::instance()->createPipe();
    current_process->getOpenPipes().push_back(ustl::pair<size_t, size_t>(pipe->getReadPipeFd(), pipe->getWritePipeFd()));
    pipe->changeOpenFiledescriptors(2);

    file_descriptor_array[0] = pipe->getReadPipeFd();
    file_descriptor_array[1] = pipe->getWritePipeFd();
    return 0;
  }

  return -1;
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
size_t Syscall::pthread_create(size_t* thread, size_t* attr , void* start_routine, void* arg , void* pthread_wrapper)
{
  auto current_process = ((UserThread*)currentThread)->getUserProcess();

  UserThread* new_thread;
  thread_creation_attr attribute_copy = {0, 0, 0, {0}, 0, 20480, nullptr, 4096, nullptr, 1};

  if (attr && (pointer)attr <= USER_BREAK) {
    attribute_copy = *(thread_creation_attr*)attr;
  }

  new_thread = current_process->createUserThread(start_routine, arg, pthread_wrapper, attribute_copy);

  if (thread && (pointer) thread <= USER_BREAK)
  {
    *thread = new_thread->getTID();
  }

  Scheduler::instance()->addNewThread(new_thread);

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

    auto current_user_thread = ((UserThread*)currentThread);

    if ((CancelState(state) == CancelState::CANCEL_ENABLE || CancelState(state) == CancelState::CANCEL_DISABLE))
    {
        if (oldstate && (pointer)oldstate <= USER_BREAK)
        {
            *oldstate = static_cast<size_t>(current_user_thread->getCancelState());
        }
        current_user_thread->setCancelState(CancelState(state));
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
        if (oldtype && (pointer)oldtype <= USER_BREAK)
        {
            *oldtype = static_cast<size_t>(currentUserThread->getCancelType());
        }
        return 0;
    }

    return -1;
}

void Syscall::pthread_exit(size_t retval)
{
  debug(SYSCALL, "[%zu] pthread exit called with %zu\n", ((UserThread*)currentThread)->getTID(), retval);
  ((UserThread*)currentThread)->threadExit(retval);
}

size_t Syscall::pthread_join(size_t thread, void **value_ptr)
{
    if (((pointer)value_ptr >= USER_BREAK) || ((pointer)value_ptr + sizeof(void*) > USER_BREAK))
      return -1;

    UserThread *current_thread = ((UserThread*)currentThread);
    UserThread *joinee_thread;
    UserThread* check_thread_for_loop_join;

    UserProcess *current_process = current_thread->getUserProcess();

    size_t syscall_return_value = -1;
    size_t thread_return_value = -1;

    if (currentThread->getTID() == thread)
    {
      debug(SYSCALL, "Deadlock: current thread %zu is attempting to join itself\n", thread);
      goto exit;
    }

    // check if the thread is in the alive thread map
    current_process->getThreadMapLock().acquire();
    joinee_thread = current_process->getUserThread(thread);

    if (!joinee_thread) {
      debug(SYSCALL, "joinee_thread id %zu is not in the alive thread map of the current process\n", thread);
      current_process->getThreadMapLock().release();
      goto check_dead_thread_map;
    }

    // check if the thread is joinable
    if (joinee_thread->isDetached())
    {
      debug(SYSCALL, "Trying to join a detached thread\n");
      current_process->getThreadMapLock().release();
      goto exit;
    }

    // check for the circular join
    for (check_thread_for_loop_join = joinee_thread->getThreadToJoin();
         check_thread_for_loop_join;
         check_thread_for_loop_join = check_thread_for_loop_join->getThreadToJoin()) {

      if (check_thread_for_loop_join == current_thread) {
        debug(SYSCALL, "Deadlock: the join will create a loop deadlock\n");
        goto exit;
      }
    }

    debug(SYSCALL, "%p is trying to join %p\n", currentThread, joinee_thread);
    current_thread->setThreadToJoin(joinee_thread);
    joinee_thread->getJoinerCondList().push_back(&current_thread->getRetvalCondition());

    // waiting for the signal
    current_thread->getRetvalCondition().wait();
    current_thread->setThreadToJoin(nullptr);
    current_process->getThreadMapLock().release();

check_dead_thread_map:
  current_process->getDeadThreadMapLock().acquire();

  if (current_process->isInDeadThreadMap(thread)) {
    debug(SYSCALL, "Thread %zu is in the dead thread map\n", thread);
    thread_return_value = current_process->getDeadThreadMap()[thread];
    current_process->deleteDeadThreadFromMap(thread);
    syscall_return_value = 0;
  }

  current_process->getDeadThreadMapLock().release();

exit:
  if (value_ptr && syscall_return_value == 0)
    *value_ptr = (void*)thread_return_value;

  return syscall_return_value;
}

size_t Syscall::pthread_detach(size_t thread_id) {
    auto current_process = ((UserThread*)currentThread)->getUserProcess();

    ScopeLock mapLock(current_process->getThreadMapLock());
    auto detach_thread = current_process->getUserThread(thread_id);

    if (detach_thread){
      detach_thread->setDetached(true);
      return 0;
    } else {
      return -1;
    }
}

void Syscall::sleep(size_t seconds) {
  usleep(seconds * 1000000);
}

void Syscall::usleep(size_t usec) {
  ((UserThread *) currentThread)->usleep(usec);
}

size_t Syscall::clock() {
  return ((UserThread *) currentThread)->getUserProcess()->getTimeLord()->getCurrentCpuTimeUsage();
}

// TODO: Only one thread should be able to perform exec at a time (Flag like in pthread_create)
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

    current_process->setExecFd(VfsSyscall::open(local_path, O_RDONLY));
    Loader* new_loader = nullptr;

    if (current_process->getExecFd() > 0){
      new_loader = Loader::createLoader(current_process->getExecFd());
    } else {
      debug(SYSCALL, "Error in execv: loading failed.\n");
      VfsSyscall::close(current_process->getExecFd());
      return -1;
    }

    //Checks for argv
    if (argv == nullptr || (pointer)argv > USER_BREAK) {
      goto afterArg;
    }

    //Checking every single address of every argument
    for (i = 0; argv[i]; i++){
      temp_arg = "";
      if ((pointer)&argv[i][0] > USER_BREAK || &argv[i][0] == nullptr){
        delete new_loader;
        new_loader = nullptr;
        debug(USERPROCESS, "Deleted loader\n");

        VfsSyscall::close(current_process->getExecFd());
        return -1;
      }
      for (j = 0; argv[i][j] != '\0'; j++, bytecount++){
        if ((pointer)&argv[i][j] > USER_BREAK || &argv[i][j] == nullptr || bytecount > PAGE_SIZE){
          delete new_loader;
          new_loader = nullptr;
          debug(USERPROCESS, "Deleted loader\n");

          VfsSyscall::close(current_process->getExecFd());
          return -1;
        }
        temp_arg.push_back(argv[i][j]);
      }
      debug(SYSCALL, "Temp arg %s Address %p I = %lu\n", temp_arg.c_str(), argv[i], i);
      arglist.insert(arglist.end(), temp_arg);
    }

    argc = i;

    if (argc == 0){
      goto afterArg;
    }

    //Map a page for the arguments here (or use the reserved one if we have one)
    new_loader->arch_memory_.getArchMemoryLock().acquire();
    page_for_stack = PageManager::instance()->allocPPN();
    virtual_page = current_process->getRandomVPN(1, 0);
    debug(SYSCALL, "GOT VIRTUAL PAGE %lu\n", virtual_page);
    vpn_mapped = new_loader->arch_memory_.mapPage(virtual_page, page_for_stack, 1);
    assert(vpn_mapped && "Virtual page was already mapped!");
    page_start = (void*) (USER_BREAK - PAGE_SIZE * ((USER_BREAK / PAGE_SIZE) - virtual_page - 1));
    new_loader->arch_memory_.getArchMemoryLock().release();
    debug(SYSCALL, "Page start %p Bytecount %lu\n", page_start, bytecount);

afterArg:
    //Get old Resources which need to be cleared later
    Loader* old_loader = current_process->getLoader();
    ustl::list<size_t> old_pages = ustl::list(((UserThread *)currentThread)->getVirtualPagesList());
    int32 old_fd = current_process->getFd();
    ArchThreadRegisters* old_user_registers = currentThread->user_registers_;

    //killing running threads
    current_process->clearThreads();

    //wait for threads to be killed
    while (current_process->getActiveThreadCount() > 1);

    //Setting new values (Process & Thread)
    current_process->setFilename(local_path);
    current_process->setFd(current_process->getExecFd());
    current_process->setExecFd(-1);
    current_process->setLoader(new_loader);
    currentThread->loader_ = current_process->getLoader();
    ((UserThread *) currentThread)->createUserRegistersAndStack();
    if (virtual_page != 0){
      ((UserThread *)currentThread)->getVirtualPagesList().push_back(virtual_page);
    }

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

    old_loader->arch_memory_.getArchMemoryLock().acquire();
    for(auto vpn : old_pages)
    {
      debug(SYSCALL, "UNMAPPING VIRTUAL PAGE %lu\n", vpn);
      old_loader->arch_memory_.unmapPage(vpn);
    }
    old_pages.clear();
    old_loader->arch_memory_.getArchMemoryLock().release();
    delete old_loader;
    old_loader = 0;

    debug(SYSCALL, "END of exec %p\n", currentThread->loader_->getEntryFunction());
    return 0;
}

size_t Syscall::waitpid(size_t pid, pointer status, size_t options)
{
  if ((status >= USER_BREAK) || (status + sizeof(int) > USER_BREAK))
    return -1;

  return ProcessRegistry::instance()->waitProcess(pid, (int*)status, options);
}

size_t Syscall::getpid() {
  return ((UserThread*)currentThread)->getUserProcess()->getPid();
}