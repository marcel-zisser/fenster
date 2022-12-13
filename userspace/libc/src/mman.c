#include "sys/mman.h"
#include "syscall.h"
#include "../../../common/include/kernel/syscall-definitions.h"


/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
void* mmap(void* start, size_t length, int prot, int flags, int fd,
           off_t offset)
{
  // length must be greater than 0, offset has to be multiple of page size
  if(length == 0 || offset % 4096 != 0){
    return (void*)-1;
  }

  // one of those flags have to be set
  if(!(flags & MAP_SHARED || flags & MAP_PRIVATE)){
    return (void*)-1;
  }

  if(flags & MAP_ANONYMOUS && fd != -1 && offset != 0){ 
    return (void*)-1;
  }

  size_t flags_prot = prot | flags;

  return (void*)__syscall(sc_mmap, (size_t)start, length, flags_prot, fd, offset);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int munmap(void* start, size_t length)
{
  if((size_t)start % 4096 != 0){
    return -1;
  }
  return __syscall(sc_munmap, (size_t)start, length, 0, 0, 0);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int shm_open(const char* name, int oflag, mode_t mode)
{
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int shm_unlink(const char* name)
{
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int mprotect(void *addr, size_t len, int prot)
{
  return -1;
}

