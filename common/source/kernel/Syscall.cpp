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
#include "DescriptorDecryptor.h"
#include "Dentry.h"
#include "SharedMemoryManager.h"
#include "ScopeLock.h"
#include "MmapObject.h"
#include "File.h"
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
      return_value = sleep(arg1);
      break;
    case sc_usleep:
      return_value = usleep(arg1);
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
      return_value = execv((const char*)arg1, (char*)arg2, arg3);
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
    case sc_lseek:
      return_value = lseek(arg1, arg2, arg3);
      break;
    case sc_dup:
      return_value = dup(arg1);
      break;
    case sc_dup2:
      return_value = dup2(arg1, arg2);
      break;
    case sc_getcwd:
      return_value = getcwd(arg1, arg2);
      break;
    case sc_link:
      return_value = link((const char* )arg1, (const char*)arg2);
      break;
    case sc_sbrk:
      return_value = (size_t)sbrk(arg1);
      break;
    case sc_brk:
      //TODO remove overlocking (lock brk with own lock)
      SwappingThread::instance()->getSwappingLock().acquire();
      SwappingThread::instance()->getIPTLock().acquire();
      SwappingThread::instance()->getSwapDeviceMapLock().acquire();
      current_user_thread->getUserProcess()->getLoader()->arch_memory_.getArchMemoryLock().acquire();
      return_value = brk((void*)arg1);
      current_user_thread->getUserProcess()->getLoader()->arch_memory_.getArchMemoryLock().release();
      SwappingThread::instance()->getSwapDeviceMapLock().release();
      SwappingThread::instance()->getIPTLock().release();
      SwappingThread::instance()->getSwappingLock().release();
      break;
    case sc_shm_open:
      return_value = shm_open((const char*)arg1, (int)arg2, arg3);
      break;
    case sc_shm_unlink:
      return_value = shm_unlink((const char*)arg1);
      break;
    case sc_ftruncate:
      return_value = ftruncate((size_t)arg1, arg2);
      break;
    case sc_mmap:
      return_value = mmap(arg1, arg2, arg3, arg4, arg5);
      break;
    case sc_munmap:
      return_value = munmap(arg1, arg2);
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

  //ScopeLock lock(VfsSyscall::getVfsLock());
  VfsSyscall::readdir(pathname, buffer, size);
}

size_t Syscall::link(const char* oldpath, const char* newpath) {
  if ((oldpath && (size_t)oldpath >= USER_BREAK) || (newpath && (size_t)newpath >= USER_BREAK)) {
    return -1;
  }

  ScopeLock lock(VfsSyscall::getVfsLock());
  return VfsSyscall::link(oldpath, newpath);
}

void Syscall::exit(size_t exit_code)
{
  auto current_process = ((UserThread*)currentThread)->getUserProcess();
  debug(SYSCALL, "Syscall::EXIT: called for process %zd, exit_code: %zd\n", current_process->getPid(), exit_code);

  current_process->processExit(exit_code);

  pthread_exit(exit_code);
}

size_t Syscall::fork()
{
  UserProcess* parent_process = ((UserThread*)currentThread)->getUserProcess();
  size_t child_process_id = ProcessRegistry::instance()->forkProcess(parent_process);
  return child_process_id;
}

size_t Syscall::write(size_t local_fd, pointer buffer, size_t size)
{
  //WARNING: this might fail if Kernel PageFaults are not handled
  if ((buffer >= USER_BREAK) || (buffer + size > USER_BREAK))
  {
    return -1U;
  }

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  current_process->getLocalFdMapLock().acquire();
  DescriptorDecryptor* fd_pair = current_process->getDescriptorDecryptor(local_fd);
  if (!fd_pair) {
    current_process->getLocalFdMapLock().release();
    return -1;
  }
  current_process->getLocalFdMapLock().release();

  size_t num_written = 0;

  if (fd_pair->getGlobalFd() == fd_stdout) {
    kprintf("%.*s", (int)size, (char*) buffer);
    num_written = size;
  }
  else if (fd_pair->getGlobalFd() == fd_pipes) {
    num_written = ProcessRegistry::instance()->writeToPipe(local_fd, (char*) buffer, size);
  }
  else if (fd_pair->getGlobalFd() != -1) {
    // ScopeLock lock(VfsSyscall::getVfsLock());
    num_written = VfsSyscall::write(fd_pair->getGlobalFd(), (char*) buffer, size);
  }
  else {
    num_written = -1;
  }

  current_process->getLocalFdMapLock().acquire();
  fd_pair->closeReference();
  current_process->getLocalFdMapLock().release();

  return num_written;
}

size_t Syscall::read(size_t local_fd, pointer buffer, size_t count)
{
  if ((buffer >= USER_BREAK) || (buffer + count > USER_BREAK))
  {
    return -1U;
  }

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  current_process->getLocalFdMapLock().acquire();
  DescriptorDecryptor* fd_pair = current_process->getDescriptorDecryptor(local_fd);
  if (!fd_pair) {
    current_process->getLocalFdMapLock().release();
    return -1;
  }
  current_process->getLocalFdMapLock().release();

  size_t num_read = 0;

  if (fd_pair->getGlobalFd()  == fd_stdin) {
    num_read = currentThread->getTerminal()->readLine((char*) buffer, count); //this doesn't! terminate a string with \0, gotta do that yourself
  }
  else if (fd_pair->getGlobalFd() == fd_pipes) {
    num_read = ProcessRegistry::instance()->readFromPipe(local_fd, (char*) buffer, count);
  }
  else if (fd_pair->getGlobalFd() != -1) {
//    ScopeLock lock(VfsSyscall::getVfsLock());
    num_read = VfsSyscall::read(fd_pair->getGlobalFd(), (char*) buffer, count);
  }
  else {
    num_read = -1;
  }

  current_process->getLocalFdMapLock().acquire();
  fd_pair->closeReference();
  current_process->getLocalFdMapLock().release();

  debug(SYSCALL, "Syscall::read: %.*s\n", (int)num_read, (char*) buffer);
  return num_read;
}

size_t Syscall::close(size_t local_fd)
{
  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  current_process->getLocalFdMapLock().acquire();

  DescriptorDecryptor* fd_pair = current_process->deleteFromLocalFdMap(local_fd); // only this thread can wait on the condition

  if (!fd_pair) {
    current_process->getLocalFdMapLock().release();
    return -1;
  }

  debug(SYSCALL, "close: reference count: %zu, local_fd: %zu, global_fd: %d", fd_pair->getReferenceCount(), fd_pair->getLocalFd(), fd_pair->getGlobalFd());
  while (fd_pair->getReferenceCount() != 0) { // a reading thread may acquire the lock first and open a reference
    fd_pair->waitOnNoReferences();
  }
  // the pair is not in the list anymore, hence once this thread has successfully acquired the lock, the reference is 0 and no other thread can open it any more
  current_process->getLocalFdMapLock().release(); // we can

  size_t ret_val = fd_pair->closeDescriptor();
  delete fd_pair;

  return ret_val;
}

size_t Syscall::open(size_t path, size_t flags)
{
  if (path >= USER_BREAK)
  {
    return -1U;
  }

//  VfsSyscall::getVfsLock().acquire();
  int32 global_fd = VfsSyscall::open((char*) path, flags);
//  VfsSyscall::getVfsLock().release();

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();
  ScopeLock lock(current_process->getLocalFdMapLock());

  DescriptorDecryptor* fd_pair = current_process->insertIntoLocalFdMap(global_fd);
  if (!fd_pair) {
    return -1;
  }
  fd_pair->setOflag(flags);

  return fd_pair->getLocalFd();
}

size_t Syscall::pipe(int file_descriptor_array[2])
{
  if(!file_descriptor_array || (pointer)file_descriptor_array >= USER_BREAK || (pointer)(file_descriptor_array + 2) > USER_BREAK)
  {
    return -1;
  }

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  ScopeLock fd_lock(current_process->getLocalFdMapLock()); // other threads shouldn't access the fd map until the pipe creation is done

  DescriptorDecryptor* local_fd_read = current_process->insertIntoLocalFdMap(fd_pipes);
  if (!local_fd_read) {
    return -1;
  }

  DescriptorDecryptor* local_fd_write = current_process->insertIntoLocalFdMap(fd_pipes);
  if (!local_fd_write) {
    return -1;
  }

  ScopeLock pipe_lock(ProcessRegistry::instance()->getPipeListLock());
  Pipe* pipe = ProcessRegistry::instance()->createPipe(local_fd_read->getLocalFd(), local_fd_write->getLocalFd());

  file_descriptor_array[0] = pipe->getReadPipeFd();
  file_descriptor_array[1] = pipe->getWritePipeFd();

  return 0;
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
//  VfsSyscall::getVfsLock().acquire();
  ssize_t fd = VfsSyscall::open((const char*) path, O_RDONLY);
  if (fd == -1)
  {
//    VfsSyscall::getVfsLock().release();
    return -1U;
  }
  VfsSyscall::close(fd);
//  VfsSyscall::getVfsLock().release();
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
  size_t temp_tid = -1;
  auto current_process = ((UserThread*)currentThread)->getUserProcess();

  UserThread* new_thread;
  thread_creation_attr attribute_copy = {0, 0, 0, {0}, 0, 20480, nullptr, 4096, nullptr, 1};

  if (attr && (pointer)attr < USER_BREAK) {
    attribute_copy = *(thread_creation_attr*)attr;
  }
  if(!creationAttributesValid(attribute_copy))
    return -1;

  new_thread = current_process->createUserThread(start_routine, arg, pthread_wrapper, attribute_copy);

  if (thread && (pointer) thread <= USER_BREAK)
  {
    temp_tid = new_thread->getTID();
  }

  Scheduler::instance()->addNewThread(new_thread);

  *thread = temp_tid;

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
        current_process->getThreadMapLock().release();
        goto exit;
      }
    }

    if (current_process->isExiting() == 0){
      debug(SYSCALL, "%p is trying to join %p\n", currentThread, joinee_thread);
      current_thread->setThreadToJoin(joinee_thread);
      joinee_thread->getJoinerCondList().push_back(&current_thread->getRetvalCondition());

      // waiting for the signal
      current_thread->getRetvalCondition().wait();
      current_thread->setThreadToJoin(nullptr);
      current_process->getThreadMapLock().release();
    } else {
      return -1;
    }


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

int Syscall::sleep(size_t seconds) {
  usleep(seconds * 1000);
  return 0;
}

int Syscall::usleep(size_t usec) {
  ((UserThread *) currentThread)->usleep(usec);
  return 0;
}

size_t Syscall::clock() {
  return ((UserThread *) currentThread)->getUserProcess()->getTimeLord()->getCurrentCpuTimeUsage();
}

int Syscall::execv(const char* path, char * argv __attribute__((unused)), size_t argc){
  debug(EXECV, "EXECV starting\n");
  auto current_process = ((UserThread*)currentThread)->getUserProcess();
  size_t bytecount = 0;
  size_t virtual_page = 0;
  bool vpn_mapped = false;
  void* top_of_virtual_page = nullptr;
  char** pointer_array_addr = 0;
  char* string_addr = 0;

  //Wait until other thread is finished with execv
  while(ArchThreads::atomic_add(current_process->is_execing, 0) == 1){
    Scheduler::instance()->yield();
  }

  ArchThreads::atomic_set(current_process->is_execing, 1);

  debug(EXECV, "ENTERED EXECV\n");
  ustl::string path_copy(path);

//  VfsSyscall::getVfsLock().acquire();
  int32 new_fd = (VfsSyscall::open(path_copy.c_str(), O_RDONLY));
//  VfsSyscall::getVfsLock().release();

  Loader* new_loader = nullptr;

  if (new_fd >= 0){
    new_loader = Loader::createLoader(new_fd);
  }

  if (!new_loader)
  {
    debug(EXECV, "Error in execv: loading failed.\n");
    ArchThreads::atomic_set(current_process->is_execing, 0);
    return -1;
  }

  //Get old Resources which need to be cleared later
  Loader* old_loader = current_process->getLoader();
  int32 old_fd = current_process->getFd();
  ArchThreadRegisters* old_user_registers = currentThread->user_registers_;

  current_process->setExiting(1);

  current_process->getThreadMapLock().acquire();
  for (auto & joiner : ((UserThread*)currentThread)->getJoinerCondList())
    joiner->signal();

  ((UserThread*)currentThread)->getJoinerCondList().clear();
  current_process->getThreadMapLock().release();
  //wait for threads to be killed
  while (current_process->getActiveThreadCount() > 1)
    Scheduler::instance()->yield();

  current_process->setExiting(0);
  //accessing the ident address of the page we will map in the new loader
  PagePreallocator preallocator(4);
  pointer_array_addr = (char**)ArchMemory::getIdentAddressOfPPN(preallocator.peekLastPage());
  //leaving space for the pointers to the strings + 1 Null pointer
  string_addr = (char*)pointer_array_addr +  sizeof(char*) * (argc + 1);
  //copying arguments to the page
  if (argc > 0){
    for (size_t i = 0; i < argc; i++)
    {
      *pointer_array_addr = string_addr;
      memcpy(string_addr, argv + bytecount, strlen(argv + bytecount) + 1);
      pointer_array_addr++;
      string_addr = string_addr + strlen(argv + bytecount) + 1;
      bytecount += strlen(argv + bytecount) + 1;
    }
    //Setting last pointer to zero
    *pointer_array_addr = 0;
  }

  //Setting new values (Process & Thread)
  current_process->setFilename(path_copy.c_str());
  current_process->setFd(new_fd);
  current_process->setLoader(new_loader);
  currentThread->loader_ = current_process->getLoader();
  ((UserThread *) currentThread)->createUserRegistersAndStack();

  //Map the ppn to a vpn (for the arguments)
  new_loader->arch_memory_.getArchMemoryLock().acquire();

  virtual_page = current_process->getRandomVPN(1, 0);
  debug(EXECV, "GOT VIRTUAL PAGE %lu\n", virtual_page);
  new_loader->arch_memory_.getArchMemoryLock().release();

  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  currentThread->loader_->arch_memory_.getArchMemoryLock().acquire();
  vpn_mapped = new_loader->arch_memory_.mapPage(virtual_page, &preallocator, 1);
  currentThread->loader_->arch_memory_.getArchMemoryLock().release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();

  assert(vpn_mapped && "Virtual page was already mapped!");

  top_of_virtual_page = (void*) (USER_BREAK - PAGE_SIZE * ((USER_BREAK / PAGE_SIZE) - virtual_page - 1));
  debug(EXECV, "Page start %p\n", top_of_virtual_page);

  //Putting VirtualPage for the arguments into the mapped page list to get unmapped if thread gets destroyed
  if (virtual_page != 0){
    ((UserThread *)currentThread)->getVirtualPagesList().push_back(virtual_page);
  }

  //Resetting the pointers to a virtual address (instead of the ident address)
  char** temp = (char**)top_of_virtual_page - (PAGE_SIZE / 8);
  string_addr = (char*)temp +  sizeof(char*) * (argc + 1);
  for (size_t i = 0; i < argc; i++){
    temp[i] = string_addr;
    string_addr = string_addr + strlen(temp[i])+1;
  }

  if (argc > 0){
    ArchThreads::atomic_set(currentThread->user_registers_->rdi, (pointer) argc);
    ArchThreads::atomic_set(currentThread->user_registers_->rsi, (pointer) top_of_virtual_page - PAGE_SIZE);
  }

  //Clear Resources which are not needed anymore
//  VfsSyscall::getVfsLock().acquire();
  if (old_fd >= 0)
    VfsSyscall::close(old_fd);
//  VfsSyscall::getVfsLock().release();

  delete old_user_registers;
  old_user_registers = 0;

  SwappingThread::instance()->getSwappingLock().acquire();
  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  delete old_loader;
  old_loader = 0;
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();
  SwappingThread::instance()->getSwappingLock().release();

  debug(EXECV, "END of exec %p\n", currentThread->loader_->getEntryFunction());
  ArchThreads::atomic_set(current_process->is_execing, 0);

  currentThread->switch_to_userspace_ = 1;
  Scheduler::instance()->yield();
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

size_t Syscall::lseek(size_t local_fd, size_t offset, size_t whence) {
  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  current_process->getLocalFdMapLock().acquire();
  DescriptorDecryptor* fd_pair = current_process->getDescriptorDecryptor(local_fd);
  if (!fd_pair) {
    current_process->getLocalFdMapLock().release();
    return -1;
  }
  current_process->getLocalFdMapLock().release();

//  VfsSyscall::getVfsLock().acquire();
  auto resulting_offset_location = VfsSyscall::lseek(fd_pair->getGlobalFd(), offset, whence);
//  VfsSyscall::getVfsLock().release();

  current_process->getLocalFdMapLock().acquire();
  fd_pair->closeReference();
  current_process->getLocalFdMapLock().release();

  return resulting_offset_location;
}

size_t Syscall::dup(size_t oldfd) {

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  current_process->getLocalFdMapLock().acquire();
  DescriptorDecryptor* fd_pair = current_process->getDescriptorDecryptor(oldfd);

  if (!fd_pair) {
    current_process->getLocalFdMapLock().release();
    return -1;
  }
  current_process->getLocalFdMapLock().release();

//  VfsSyscall::getVfsLock().acquire();
  auto new_global_fd = VfsSyscall::copy(fd_pair->getGlobalFd());
//  VfsSyscall::getVfsLock().release();

  current_process->getLocalFdMapLock().acquire();
  fd_pair->closeReference();
  current_process->getLocalFdMapLock().release();

  DescriptorDecryptor *new_fd;

  current_process->getLocalFdMapLock().acquire();

  size_t newfd = current_process->getNextLowestUnusedFd();
  new_fd = current_process->insertIntoLocalFdMap(new_global_fd, newfd);

  current_process->getLocalFdMapLock().release();

  return new_fd->getLocalFd();
}


size_t Syscall::dup2(size_t old, size_t newfd) {

  UserProcess* current_process = ((UserThread*)currentThread)->getUserProcess();

  current_process->getLocalFdMapLock().acquire();
  DescriptorDecryptor* fd_pair = current_process->getDescriptorDecryptor(old);
  if (!fd_pair) {
    current_process->getLocalFdMapLock().release();
    return -1;
  }
  current_process->getLocalFdMapLock().release();

//  VfsSyscall::getVfsLock().acquire();
  auto new_global_fd = VfsSyscall::copy(fd_pair->getGlobalFd());
//  VfsSyscall::getVfsLock().release();

  current_process->getLocalFdMapLock().acquire();
  fd_pair->closeReference();
  current_process->getLocalFdMapLock().release();

  DescriptorDecryptor *new_fd;

  do {
    close(newfd);

    current_process->getLocalFdMapLock().acquire();
    new_fd = current_process->insertIntoLocalFdMap(new_global_fd, newfd);
    current_process->getLocalFdMapLock().release();

  } while (new_fd == nullptr);

  return new_fd->getLocalFd();
}

size_t Syscall::getcwd(size_t buf, size_t size) {

  if (buf >= USER_BREAK || buf + size >= USER_BREAK)
    return -1;

  ustl::string curr_dir_path = (::getcwd()->getPwd().dentry_)->getName();
  curr_dir_path.copyto((char*)buf, size);

  return buf;
}

bool Syscall::creationAttributesValid(thread_creation_attr attr) {
  if(attr.detach_state != 0 && attr.detach_state != 1)
    return false;

  if(attr.scope != 0 && attr.scope != 1)
    return false;

  if(attr.sched_policy != 0 && attr.sched_policy != 1)
    return false;

  if(attr.inherit_scheduler != 0 && attr.inherit_scheduler != 1)
    return false;

  if((pointer)attr.stackaddr >= USER_BREAK)
    return false;

  if(attr.stacksize < PAGE_SIZE)
    return false;

  return true;
}

void* Syscall::sbrk(size_t increment){
  SwappingThread::instance()->getSwappingLock().acquire();
  SwappingThread::instance()->getIPTLock().acquire();
  SwappingThread::instance()->getSwapDeviceMapLock().acquire();
  ((UserThread*)currentThread)->getUserProcess()->getLoader()->arch_memory_.getArchMemoryLock().acquire();
  int64_t signed_increment = (int64_t) increment;
  debug(HEAP, "SBRK Called with signed value %li\n", signed_increment);

  UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
  Loader* currentLoader = currentProcess->getLoader();

  pointer prev_addr = currentLoader->brk_addr_;

  if (brk((void*)(prev_addr + signed_increment)) == -1){
    ((UserThread*)currentThread)->getUserProcess()->getLoader()->arch_memory_.getArchMemoryLock().release();
    SwappingThread::instance()->getIPTLock().release();
    SwappingThread::instance()->getSwappingLock().release();
    return (void*)-1;
  }

  ((UserThread*)currentThread)->getUserProcess()->getLoader()->arch_memory_.getArchMemoryLock().release();
  SwappingThread::instance()->getSwapDeviceMapLock().release();
  SwappingThread::instance()->getIPTLock().release();
  SwappingThread::instance()->getSwappingLock().release();
  return (void*)prev_addr;
}


int Syscall::brk(void* new_brk){
  size_t new_page_amount = 0;
  size_t old_page_amount = 0;
  size_t remainder = 0;

  UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
  Loader* currentLoader = currentProcess->getLoader();


  int64_t signed_increment = (pointer)new_brk - currentLoader->brk_addr_;
  debug(HEAP, "BRK Called new_brk: %p current_brk: %ld increment: %li\n", new_brk, currentLoader->brk_addr_, signed_increment);

  pointer prev_brk = currentLoader->brk_addr_;

  if (currentLoader->brk_addr_ + (signed_increment * sizeof(char)) < currentLoader->heap_start){
    return -1;
  }

  if (currentLoader->brk_addr_ + (signed_increment * sizeof(char)) >= HEAP_END){
    return -1;
  }

  currentLoader->brk_addr_ = currentLoader->brk_addr_ + (signed_increment * sizeof(char));

  debug(HEAP, "New brk: %p\n", currentLoader->brk_addr_);

  // check if unmapping/mapping/nothing has to be done

  new_page_amount = (currentLoader->brk_addr_ - currentLoader->heap_start) / PAGE_SIZE;
  remainder = (currentLoader->brk_addr_ - currentLoader->heap_start) % PAGE_SIZE;

  if (remainder > 0)
    new_page_amount++;

  old_page_amount = (prev_brk - currentLoader->heap_start) / PAGE_SIZE;
  remainder = (prev_brk - currentLoader->heap_start) % PAGE_SIZE;

  if (remainder > 0)
    old_page_amount++;


  int64 diff = new_page_amount - old_page_amount;
  if (diff >= 0){

    size_t start_vpn = ((prev_brk) / PAGE_SIZE);
    remainder = (prev_brk) % PAGE_SIZE;

    if (remainder > 0)
      start_vpn++;

  } else {
    size_t start_vpn = ((prev_brk) / PAGE_SIZE);
    remainder = (prev_brk) % PAGE_SIZE;

    if (remainder > 0)
      start_vpn++;

    for (int64 i = 0; diff - i < 0 ; i--){
      start_vpn--;
      if (currentLoader->arch_memory_.isPageMapped(start_vpn)){
        debug(HEAP, "UNMPAPPING VPN: %lu\n", start_vpn);
        currentLoader->arch_memory_.unmapPage(start_vpn);
      }
    }
  }

  debug(HEAP, "Pages to map: %li\n", diff);
  //currentLoader->arch_memory_.m

  debug(HEAP, "BRK SUCCESSFULL\n");
  return 0;
}

size_t Syscall::shm_open(const char* path, int oflag , size_t mode){
  // TODO TUTOR [SHM] Watch out for huge strings, syscall may be called directly...
  // TODO TUTOR [SHM] Kernel pointers! Memory leaks (-> local char array)!
  // TODO: is this enough?

  if(path == nullptr || (void*)path >= (void*)USER_BREAK){
    return -1;
  }

  if(strlen(path) > 256){
    return -1;
  }
  char path_copy[256];

  size_t i = 0;
  for (; i < 256 && i < strlen(path) ; i++){
    path_copy[i] = path[i];
    if(i != 0 && path[i] == '/')
      return -1;
  }
  if (path_copy[i] != '\0')
    path_copy[i] = '\0';


  ustl::string path_ = path_copy;
  
  SharedMemoryObject *shm_object = nullptr;

  ScopeLock lock(SharedMemoryManager::instance()->getShmMapLock());

  if(oflag & O_CREAT){
    if(SharedMemoryManager::instance()->exists(path_)){
      if(oflag & O_EXCL){
        return -1;
      }
      shm_object = SharedMemoryManager::instance()->getShmMap()[path_];
    } else {
      // TODO TUTOR [SHM] Why store pointers instead of just... objects?
      shm_object = new SharedMemoryObject(path, oflag, mode);
      debug(SHARED_MEM, "created shm_obj '%s'\n", path_.c_str());
      SharedMemoryManager::instance()->insertShmObject(path_, shm_object);
    }
  } else {
    if(!SharedMemoryManager::instance()->exists(path_)){
      debug(SHARED_MEM, "ERROR: O_CREAT is no specified AND path is not found\n");
      return -1;
    }
    shm_object = SharedMemoryManager::instance()->getShmMap()[path_];
    debug(SHARED_MEM, "found shm_obj '%s'\n", path_.c_str());
  }
  UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
  currentProcess->getLocalFdMapLock().acquire();
  DescriptorDecryptor *decryptor = currentProcess->insertIntoLocalFdMap(shm_object, oflag, mode);

  shm_object->getReferencesLock().acquire();
  shm_object->increaseReferenceCount();
  shm_object->getReferencesLock().release();
  
  size_t fd = decryptor->getLocalFd();
  currentProcess->getLocalFdMapLock().release();
  debug(SHARED_MEM, "return shm with fd %ld and obj %p\n", fd, shm_object);
  return fd;
}

size_t Syscall::shm_unlink(const char* path __attribute__((unused))){

  if(path == nullptr || (void*)path >= (void*)USER_BREAK){
    return -1;
  }

  if(strlen(path) > 256){
    return -1;
  }
  char path_copy[256];

  size_t i = 0;
  for (; i < 256 && i < strlen(path) ; i++){
    path_copy[i] = path[i];
    if(i != 0 && path[i] == '/')
      return -1;
  }
  if (path_copy[i] != '\0')
    path_copy[i] = '\0';


  ustl::string path_ = path_copy;
  size_t retval = 0;
  SharedMemoryManager::instance()->getShmMapLock().acquire();

  if(SharedMemoryManager::instance()->exists(path_)){
    SharedMemoryObject* shm_obj = SharedMemoryManager::instance()->getShmMap()[path_];
    SharedMemoryManager::instance()->getShmMap().erase(path_);
    shm_obj->getReferencesLock().acquire();
    if(shm_obj->getReferenceCount() == 0){
      shm_obj->getReferencesLock().release();
      delete shm_obj;
    } else {
      shm_obj->getReferencesLock().release();
      shm_obj->setUnlinked(true);
    }
    SharedMemoryManager::instance()->getShmMapLock().release();
  } else {
    retval = -1;
    SharedMemoryManager::instance()->getShmMapLock().release();
  }
  return retval;

}

size_t Syscall::ftruncate(int fd __attribute__((unused)), size_t length ){
  UserProcess *currentProcess = ((UserThread*)currentThread)->getUserProcess();
  currentProcess->getLocalFdMapLock().acquire();
  DescriptorDecryptor* decryptor = currentProcess->getDescriptorDecryptor(fd, false);
  if(decryptor == nullptr){
    currentProcess->getLocalFdMapLock().release();
    debug(SHARED_MEM, "ERROR: fd didn't exist\n");
    return -1;
  }

  if(decryptor->getOflag() & O_RDONLY){
    currentProcess->getLocalFdMapLock().release();
    debug(SHARED_MEM, "ERROR: you can't ftruncate when the fd is opened RDONLY\n");
    return -1;
  }

  if(decryptor->getShmObject() == nullptr){
    FileDescriptor* fdesc = VfsSyscall::getFileDescriptor(decryptor->getGlobalFd());
    fdesc->getFile()->setSize(length);
  } else {
    SharedMemoryObject *shm_obj = decryptor->getShmObject();
    shm_obj->ftruncate(length);
  }
  currentProcess->getLocalFdMapLock().release();

  return 0;
}

size_t Syscall::mmap(size_t length, size_t prot, size_t flags, int fd, size_t offset){
  debug(SHARED_MEM, "mmap %ld\n", prot);
  UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
  Loader* currentLoader = currentProcess->getLoader();

  if(currentLoader->shm_addr_ + length > SHARED_MEMORY_END){
    debug(SHARED_MEM, "ERROR: trying to map over shared memory bounds\n");
    return -1;
  }

  MmapObject *mmap_obj = nullptr;

  if(flags & MmapObject::MAP_ANONYMOUS){
    mmap_obj = new MmapObject(currentLoader->shm_addr_, length, prot, flags, fd, offset);
  } else {
    SharedMemoryObject *shm_obj;
    
    ScopeLock lock(currentProcess->getLocalFdMapLock());
    DescriptorDecryptor* decryptor = currentProcess->getDescriptorDecryptor(fd, false);
    if(decryptor == nullptr){
      debug(SHARED_MEM, "ERROR: no filedescriptor found\n");
      return -1;
    }
    
    if(decryptor->getOflag() & O_RDONLY && prot & MmapObject::PROT_WRITE){
      return -1;
    }

    if (decryptor->getShmObject() == nullptr)
    {
      assert(decryptor->getGlobalFd() != -1);
      debug(SHARED_MEM, "global fd: %d\n", decryptor->getGlobalFd());
      FileDescriptor* fdesc = VfsSyscall::getFileDescriptor(decryptor->getGlobalFd());
      // fdesc->getFile()->getSize()
      mmap_obj = new MmapObject(currentLoader->shm_addr_, length, prot, flags, fd, offset, fdesc, decryptor);
    } else {
      shm_obj = decryptor->getShmObject();
      
      // TODO: what happens when shm length is smaller then mmap length??? or even 0
      debug(SHARED_MEM, "shm: %ld < %ld\n", shm_obj->getLength(), length + offset);
      if(shm_obj->getLength() < length + offset){
        return -1;
      }

      shm_obj->getReferencesLock().acquire();
      shm_obj->increaseReferenceCount();
      shm_obj->getReferencesLock().release();
      mmap_obj = new MmapObject(currentLoader->shm_addr_, length, prot, flags, fd, offset, shm_obj, decryptor);
    }
  }

  currentProcess->getMmapObjectsLock().acquire();
  currentProcess->getMmapObjects().push_back(mmap_obj);
  currentProcess->getMmapObjectsLock().release();


  return mmap_obj->getStartAddress();
}

size_t Syscall::munmap(size_t addr __attribute__((unused)), size_t length __attribute__((unused))){

  if((void*)addr >= (void*)USER_BREAK) {
    return -1;
  }

  if((void*)addr == nullptr) {
    return 0;
  }

  debug(SHARED_MEM, "munmap\n");
  size_t remainder = length % PAGE_SIZE;

  if(remainder != 0){
    length += PAGE_SIZE - remainder;
  }
  assert(length % PAGE_SIZE == 0);

  UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
  // debug(SHARED_MEM, "mmap objs before: %ld\n", currentProcess->getMmapObjects().size());

  size_t vpn = -1;
  bool found_mmap_obj = false;

  MmapObject *mem_obj_found = nullptr;
  MmapObject *second_mem_obj = nullptr;

  size_t offset_from_start_addr = -1;
  size_t offset_from_end_addr = -1;

  int unmapping_position = 0; // -1 from beginning, 0 in the middle, 1 to the end
  size_t first_unmapped_page = -1;
  size_t last_unmapped_page  = -1;
  size_t pages_to_unmap = -1;
  size_t old_start_addr = -1;
  size_t old_end_addr = -1;

  ScopeLock lock(currentProcess->getMmapObjectsLock());
  debug(SHARED_MEM, "MmapObjects: %d\n", currentProcess->getMmapObjects().size());

  // TODO: transform mmapobjects list to a map with key -> startaddr | value -> pointer to mmap obj
  for(auto mem_obj : currentProcess->getMmapObjects()){
    mem_obj->getPageMapLock().acquire();
    debug(SHARED_MEM, "%p <= %p < %p\n", mem_obj->getStartAddress(), addr, mem_obj->getEndAddress());
    if(mem_obj->getStartAddress() <= addr &&  addr < mem_obj->getEndAddress()){
      if(addr + length > mem_obj->getEndAddress()){
        debug(SHARED_MEM, "ERROR: addr + length is too big for this mem_obj\n");
        mem_obj->getPageMapLock().release();
        return -1;
      }
      if(mem_obj->getPageMap().size() == 0){
        mem_obj->getPageMapLock().release();
        debug(SHARED_MEM, "size 0 because of ftruncate probably, return 0\n");
        return 0;
      }
      mem_obj_found = mem_obj;
      found_mmap_obj = true;
      offset_from_start_addr = addr - mem_obj->getStartAddress();
      offset_from_end_addr = addr - mem_obj->getEndAddress();

      // debug(SHARED_MEM, "start + off: %p\n", addr + offset_from_start_addr);
      first_unmapped_page = addr / PAGE_SIZE;
      last_unmapped_page  = (addr + length) / PAGE_SIZE; 
      pages_to_unmap = last_unmapped_page - first_unmapped_page;
      debug(SHARED_MEM, "offset from start addr: %d\tend %d\n", offset_from_start_addr, offset_from_end_addr);
      debug(SHARED_MEM, "start vpn: %ld\tunmapping from %ld to %ld (exclusive)\n", mem_obj->getStartAddress() / PAGE_SIZE, first_unmapped_page, last_unmapped_page);
      debug(SHARED_MEM, "unmapping %d pages \n", pages_to_unmap);

      old_start_addr = mem_obj->getStartAddress();
      old_end_addr = mem_obj->getEndAddress();

      debug(SHARED_MEM, "BEFORE COPY AND ERASE\n");
      ustl::string shared_ppns_str("");
      for(auto ppn : mem_obj->getPageMap()){
        if(ppn.second == (size_t)-1)
          shared_ppns_str.append("-1 ");
        else 
          shared_ppns_str.append(ustl::to_string(ppn.second) + " ");
      }
      debug(SHARED_MEM, "%s\n", shared_ppns_str.c_str());
      
      vpn = first_unmapped_page;

      SwappingThread::instance()->getIPTLock().acquire();
      SwappingThread::instance()->getSwappingLock().acquire();
      SwappingThread::instance()->getSwapDeviceMapLock().acquire();
      ((UserThread*)currentThread)->getUserProcess()->getLoader()->arch_memory_.getArchMemoryLock().acquire();

      debug(SHARED_MEM, "unmapping %ld pages from %ld\n", pages_to_unmap, mem_obj_found->getPageMap().size());
      for(size_t i = 0; i < pages_to_unmap; i++){
        debug(SHARED_MEM, "unmapped: %ld\n", vpn);

        if(mem_obj_found->getPageMap().at(vpn) != (size_t)-1 && currentProcess->getLoader()->arch_memory_.isPageMapped(mem_obj_found->getPageMap().at(vpn)))
          currentProcess->getLoader()->arch_memory_.unmapPage(vpn);
        vpn++;
      }

      ((UserThread*)currentThread)->getUserProcess()->getLoader()->arch_memory_.getArchMemoryLock().release();
      SwappingThread::instance()->getSwapDeviceMapLock().release();
      SwappingThread::instance()->getIPTLock().release();
      SwappingThread::instance()->getSwappingLock().release();
      
      size_t write_to_file_len = 0;

      // copy pages which should get freed from shared_ppns_ into ppns_to_free
      for(auto it = mem_obj->getPageMap().begin() + offset_from_start_addr / PAGE_SIZE; 
               it < mem_obj->getPageMap().begin() + offset_from_start_addr / PAGE_SIZE + pages_to_unmap; it++){
      
        mem_obj->getPPNsToFree().push_back(it->second);
        write_to_file_len += PAGE_SIZE;
      }

            // TODO: what if we aren't unmapping the whole mem_obj, but only a section??? should we still write the whole mapping back?
      if(mem_obj->getFileObj() != nullptr && mem_obj->getFlags() & MmapObject::MAP_SHARED){
        mem_obj->writeToFile(offset_from_start_addr, write_to_file_len);
      }


      if(offset_from_start_addr == 0){ // unmap front section
        unmapping_position = -1;

        mem_obj->setStartAddress(old_start_addr + length);
        if(mem_obj->getEndAddress() < mem_obj->getStartAddress())
          mem_obj->setEndAddress(mem_obj->getStartAddress());
        mem_obj->setLength(mem_obj->getEndAddress() - mem_obj->getStartAddress());
        size_t pages_mem_obj = mem_obj->getLength() / PAGE_SIZE;  
        mem_obj->getPageMap().erase(mem_obj->getPageMap().begin(), mem_obj->getPageMap().end() - pages_mem_obj);
      } else {
        if(addr + length == mem_obj_found->getEndAddress()){ // unmap end section
          unmapping_position = 1;

          mem_obj->setEndAddress(old_end_addr + offset_from_end_addr);
          mem_obj->setLength(mem_obj->getEndAddress() - mem_obj->getStartAddress());
          size_t pages_mem_obj = mem_obj->getLength() / PAGE_SIZE;
          mem_obj->getPageMap().erase(mem_obj->getPageMap().begin() + pages_mem_obj, mem_obj->getPageMap().end());
        } else {  // unmap middle section
          unmapping_position = 0;

          second_mem_obj = new MmapObject(*mem_obj);
          second_mem_obj->getPageMapLock().acquire();
          currentProcess->getMmapObjects().push_back(second_mem_obj);


          mem_obj->setEndAddress(old_end_addr + offset_from_end_addr);
          second_mem_obj->setStartAddress(addr + length);

          mem_obj->setLength(mem_obj->getEndAddress() - mem_obj->getStartAddress());
          second_mem_obj->setLength(second_mem_obj->getEndAddress() - second_mem_obj->getStartAddress());

          size_t pages_mem_obj = mem_obj->getLength() / PAGE_SIZE;
          size_t pages_second_mem_obj = second_mem_obj->getLength() / PAGE_SIZE;


          mem_obj->getPageMap().erase(mem_obj->getPageMap().begin() +  pages_mem_obj, mem_obj->getPageMap().end());
          debug(SHARED_MEM, "sess\n");
          second_mem_obj->getPageMap().erase(second_mem_obj->getPageMap().begin(), second_mem_obj->getPageMap().end() - pages_second_mem_obj);

          debug(SHARED_MEM, "size first:  %d\tlength: %d\n", mem_obj->getPageMap().size(), mem_obj->getLength());
          debug(SHARED_MEM, "size second: %d\tlength: %d\n", mem_obj->getPageMap().size(), second_mem_obj->getLength());
        }
      }

      debug(SHARED_MEM, "AFTER COPY AND ERASE\n");
      ustl::string shared_ppns_str2("mem_obj:\t");
      for(auto ppn : mem_obj->getPageMap()){
        if(ppn.second == (size_t)-1)
          shared_ppns_str2.append("-1 ");
        else 
          shared_ppns_str2.append(ustl::to_string(ppn.second) + " ");
      }
      debug(SHARED_MEM, "%s\n", shared_ppns_str2.c_str());

      if(second_mem_obj != nullptr){
        ustl::string shared_ppns_str3("sec_obj:\t");
        for(auto ppn : second_mem_obj->getPageMap()){
          if(ppn.second == (size_t)-1)
            shared_ppns_str3.append("-1 ");
          else 
            shared_ppns_str3.append(ustl::to_string(ppn.second) + " ");
        }
        debug(SHARED_MEM, "%s\n", shared_ppns_str3.c_str());
      }

      ustl::string free_ppns_str("free: ");
      for(auto ppn : mem_obj->getPPNsToFree()){
        if(ppn == (size_t)-1)
          free_ppns_str.append("-1 ");
        else 
          free_ppns_str.append(ustl::to_string(ppn) + " ");
      }
      debug(SHARED_MEM, "%s\n", free_ppns_str.c_str());


      debug(SHARED_MEM, "unmapping pos: %d\n", unmapping_position);
      debug(SHARED_MEM, "old range \t\t%p -> %p\n", old_start_addr, old_end_addr);
      debug(SHARED_MEM, "new mem_obj range\t%p -> %p\n", mem_obj->getStartAddress(), mem_obj->getEndAddress());
      if(second_mem_obj != nullptr)
        debug(SHARED_MEM, "new sec_obj range\t%p -> %p\n", second_mem_obj->getStartAddress(), second_mem_obj->getEndAddress());

      break;
    }
    mem_obj->getPageMapLock().release();
  }
  debug(SHARED_MEM, "Found mmap obj: %d\n", found_mmap_obj);
  if(!found_mmap_obj){
    return -1;
  }

  unmapMmapObject(mem_obj_found, pages_to_unmap);

  if(second_mem_obj != nullptr){
    unmapMmapObject(second_mem_obj, pages_to_unmap);
  }
  return 0;
}

size_t Syscall::unmapMmapObject(MmapObject* mem_obj, size_t pages_to_free){
  UserProcess *currentProcess = ((UserThread*)currentThread)->getUserProcess();

  if(mem_obj->getShmObj() != nullptr){
    // assert(!(mem_obj->getFlags() & MmapObject::MAP_ANONYMOUS) && "shm_obj should be a nullptr in a anonymous mmap obj");

    // TODO: refactor this and TEST
    debug(SHARED_MEM, "freeing %ld pages from %ld\n", pages_to_free, mem_obj->getPageMap().size());

    mem_obj->getPPNsToFree().clear();

    SharedMemoryObject *shm_obj = mem_obj->getShmObj();

    if(mem_obj->getPageMap().size() == 0){
      currentProcess->getMmapObjects().remove(mem_obj);
      mem_obj->setMapped(false); // TODO: necessary???
      mem_obj->getPageMapLock().release();
      delete mem_obj;
    } else {
      mem_obj->getPageMapLock().release();
    }

    shm_obj->getReferencesLock().acquire();
    if(shm_obj->getReferenceCount() == 0 && shm_obj->isUnlinked()){
      shm_obj->getReferencesLock().release();
      delete shm_obj;
    } else {
      shm_obj->getReferencesLock().release();
    }

  } else if(mem_obj->getFlags() & MmapObject::MAP_ANONYMOUS || mem_obj->getFileObj() != nullptr){
      
      debug(SHARED_MEM, "freeing %d pages from %ld\n", pages_to_free, mem_obj->getPPNsToFree().size());
      for(auto ppn : mem_obj->getPPNsToFree()){
        if(ppn != (size_t)-1){
          debug(USERPROCESS, "freeing %d \n", ppn);
          PageManager::instance()->freePPN(ppn);
        }
      }

      mem_obj->getPPNsToFree().clear();

      if(mem_obj->getPageMap().size() == 0){
        currentProcess->getMmapObjects().remove(mem_obj);
        mem_obj->setMapped(false); // TODO: necessary???
        mem_obj->getPageMapLock().release();
        delete mem_obj;
      } else {
        mem_obj->getPageMapLock().release();
      }
  } else {
    mem_obj->getPageMapLock().release();
  }
  return 0;
}