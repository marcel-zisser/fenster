#include "semaphore.h"
#include "unistd.h"


/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_wait(sem_t *sem)
{
  pthread_mutex_lock(&sem->mutex_lock_);
  sem->counter_--;

  if (sem->counter_ < 0)
  {
    
  }
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_trywait(sem_t *sem)
{
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_init(sem_t *sem, int pshared, unsigned value)
{
  if (sem)
  {
    pthread_mutex_init(&sem->mutex_lock_, NULL);
    sem->counter_ = value;
    return 0;
  }

  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_destroy(sem_t *sem)
{
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_post(sem_t *sem)
{
  return -1;
}


