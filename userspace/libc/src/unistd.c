#include "unistd.h"
#include "sys/syscall.h"
#include "../../../common/include/kernel/syscall-definitions.h"


/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int brk(void *end_data_segment)
{
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
void* sbrk(intptr_t increment)
{
  return (void*) -1;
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
    return -1;
}

size_t getpid()
{
  return __syscall(sc_getpid, 0x00, 0x00, 0x00, 0x00, 0x00);
}
