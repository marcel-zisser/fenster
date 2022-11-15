#pragma once
#include "pthread.h"
#include "sched.h"
#ifdef __cplusplus
extern "C" {
#endif

//semaphores typedefs
#ifndef SEM_T_DEFINED_
#define SEM_T_DEFINED_

#define SEM_VALUE_MAX 300

typedef struct
{
    unsigned int counter_;
    pthread_t* sleeper_list_start_;
    pthread_spinlock_t semaphore_lock_;
    unsigned int init_;

} sem_t;

#endif // SEM_T_DEFINED_

extern int sem_init(sem_t *sem, int pshared, unsigned value);

extern int sem_wait(sem_t *sem);

extern int sem_trywait(sem_t *sem);

extern int sem_destroy(sem_t *sem);

extern int sem_post(sem_t *sem);

#ifdef __cplusplus
}
#endif



