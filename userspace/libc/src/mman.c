#include "sys/mman.h"
#include "syscall.h"
#include "fcntl.h"
#include "string.h"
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

  if(flags & MAP_ANONYMOUS && fd != -1 && offset != 0) {
    // TODO TUTOR [SHM] You could also just ignore fd and offset in that case
    return (void*)-1;
  }

  // TODO TUTOR [SHM] Are you sure you wanna OR them together?
  //  PROT_WRITE; PROT_READ; O_RDONLY; O_RDWR;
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
  if(name == (char*)0 || name[0] != '/' || strlen(name) > 255){
    return -1;
  }

  int both_flag = oflag & O_RDONLY && oflag & O_RDWR;
  int none_flag = !(!(oflag & O_RDONLY) && !(oflag & O_RDWR));
  if(!(both_flag ^ none_flag)){ // both or none of them is invalid
    return -1;
  }

  if(!(oflag & O_RDWR) && (oflag & O_TRUNC)){ // O_RDWR has to be defined when O_TRUNC is defined
    return -1;
  }

  return __syscall(sc_shm_open, (size_t)name, (size_t)oflag, (size_t)mode, 0, 0);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int shm_unlink(const char* name)
{
  if(name == (char*)0 || name[0] != '/' || strlen(name) > 255){
    return -1;
  }
  return __syscall(sc_shm_unlink, (size_t)name, 0, 0, 0, 0);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int mprotect(void *addr, size_t len, int prot)
{
  return -1;
}

