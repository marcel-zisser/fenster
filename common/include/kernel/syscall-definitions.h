#pragma once

#define fd_stdin 0
#define fd_stdout 1
#define fd_stderr 2
#define fd_pipes 3 // reserved fd for internal handling of pipes

#define sc_exit 1
#define sc_fork 2
#define sc_read 3
#define sc_write 4
#define sc_open 5
#define sc_close 6
#define sc_link 17
#define sc_getcwd 18
#define sc_lseek 19
#define sc_dup 20
#define sc_dup2 21
#define sc_pipe 22
#define sc_pseudols 43
#define sc_outline 105
#define sc_sched_yield 158
#define sc_createprocess 191
#define sc_trace 252
#define sc_execv 979
#define sc_waitpid 980
#define sc_getpid 981

#define sc_pthread_create 1001
#define sc_pthread_exit 1002
#define sc_pthread_cancel 1003
#define sc_pthread_join 1004
#define sc_pthread_setcancelstate 1005
#define sc_pthread_setcanceltype 1006
#define sc_pthread_detach 1007

#define sc_sleep 2001
#define sc_usleep 2002
#define sc_clock 2003

#define sc_brk 3000
#define sc_sbrk 3001

#define sc_mmap 4001
#define sc_munmap 4002
#define sc_shm_open 4003
#define sc_shm_unlink 4004
#define sc_ftruncate 4005

#ifndef _BITS_TYPES_STRUCT_SCHED_PARAM
#define _BITS_TYPES_STRUCT_SCHED_PARAM 1

struct sched_param {
    int sched_priority;
};

#endif

typedef struct Attribute
{
    unsigned int detach_state;
    unsigned int scope;
    unsigned int inherit_scheduler;

    struct sched_param sched_param;
    int sched_policy;

    unsigned int stacksize;
    void* stackaddr;
    unsigned int guardsize;

    void (*exitfunc)(void *status);

    unsigned int init;
} thread_creation_attr;