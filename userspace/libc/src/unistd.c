#include "unistd.h"
#include "sys/syscall.h"
#include "stdio.h"
#include "../../../common/include/kernel/syscall-definitions.h"


/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int brk(void *end_data_segment)
{
  return __syscall(sc_brk, (size_t) end_data_segment, 0, 0, 0, 0);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
void* sbrk(intptr_t increment)
{
  return (void *) __syscall(sc_sbrk, (size_t) increment, 0, 0, 0, 0);
}

extern char *getcwd(char *buf, size_t size)
{
  return (char *) __syscall(sc_getcwd, (size_t) buf, size, 0, 0, 0);
}


/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
unsigned int sleep(unsigned int seconds)
{
    return __syscall(sc_sleep, seconds, 0x00, 0x00, 0x00, 0x00);
}


extern int usleep(useconds_t usec)
{
  return __syscall(sc_usleep, usec, 0x00, 0x00, 0x00, 0x00);
}


/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int ftruncate(int fildes, off_t length)
{
  return __syscall(sc_ftruncate, fildes, length, 0, 0 ,0);
}

size_t getpid()
{
  return __syscall(sc_getpid, 0x00, 0x00, 0x00, 0x00, 0x00);
}