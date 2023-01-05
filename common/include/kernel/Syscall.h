#pragma once


#include <types.h>
#include "Thread.h"
#include "Scheduler.h"
#include "kprintf.h"
#include "syscall-definitions.h"
#include "MmapObject.h"

class Syscall
{
  public:
  static size_t syscallException(size_t syscall_number, size_t arg1, size_t arg2, size_t arg3, size_t arg4, size_t arg5);

  static void exit(size_t exit_code);
  static size_t fork();
  static void outline(size_t port, pointer text);

  static size_t write(size_t local_fd, pointer buffer, size_t size);
  static size_t read(size_t local_fd, pointer buffer, size_t count);
  static size_t close(size_t local_fd);
  static size_t open(size_t path, size_t flags);
  static size_t pipe(int file_descriptor_array[2]);
  static size_t lseek(size_t local_fd, size_t offset, size_t whence);
  static size_t dup(size_t oldfd);
  static size_t dup2(size_t old, size_t newfd);
  static size_t getcwd(size_t buf, size_t size);
  static void pseudols(const char *pathname, char *buffer, size_t size);
  static size_t link(const char* oldpath, const char* newpath);

  static size_t createprocess(size_t path, size_t sleep);

  static void trace();

  static size_t pthread_create(size_t* thread, size_t* attr __attribute__((unused)), void* start_routine, void* arg __attribute__((unused)), void* pthread_wrapper);
  static size_t pthread_cancel(size_t thread_id);
  static size_t pthread_setcancelstate(size_t state, size_t* oldstate);
  static size_t pthread_setcanceltype(size_t type, size_t* oldtype);
  static void pthread_exit(size_t retval);
  static size_t pthread_join(size_t thread, void **value_ptr);
  static size_t pthread_detach(size_t thread_id);

  static int execv(const char* path, char* argv, size_t argc);
  static size_t waitpid(size_t pid, pointer status, size_t options);
  static int sleep(size_t seconds);
  static int usleep(size_t usec);
  static size_t clock();
  static size_t getpid();

  static void* sbrk(size_t increment);
  static int brk(void* new_brk);

  static size_t mmap(size_t length, size_t prot, size_t flags, int fd, size_t offset);
  static size_t munmap(size_t address, size_t length);
  static size_t shm_open(const char* path, int oflag, size_t mode);
  static size_t shm_unlink(const char* path);
  static size_t ftruncate(int fd, size_t length);



private:
    // https://gist.github.com/savanovich/f07eda9dba9300eb9ccf
    static unsigned long getCurrentTime();
    static bool creationAttributesValid(thread_creation_attr attr);
    static size_t unmapMmapObject(MmapObject* mem_obj, size_t first_unmapped_page, size_t old_start_addr, size_t pages_to_unmap, bool free_pages);

};

