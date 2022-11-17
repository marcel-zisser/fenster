#include "semaphore.h"
#include "unistd.h"


/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_wait(sem_t *sem)
{
  size_t rbp_iterator;
  size_t* thread_identification_pointer;
  size_t* sleeper_iterator;
  size_t* schedule_thread;


  if (sem == 0 || sem->init_ != 1){
    return -1;
  }

  //moving rbp into i
  asm ("mov %%rbp, %0\n\t"
          : "=r" (rbp_iterator));

  //jumping from bp to bp to get to the start of the stack
  while(rbp_iterator != 0) {
    thread_identification_pointer = (size_t*) rbp_iterator;
    rbp_iterator = *thread_identification_pointer;
  }

  pthread_spin_lock(&sem->semaphore_lock_);
  while (sem->counter_ < 1){
    if (sem->sleeper_list_start_ == 0) {
      sem->sleeper_list_start_ = thread_identification_pointer;
      *sem->sleeper_list_start_ = 0;
      //printf("%p %lu\n", mutex->sleeper_list_start, *mutex->sleeper_list_start);

      schedule_thread = thread_identification_pointer;
      schedule_thread++;
      pthread_spin_unlock(&sem->semaphore_lock_);
      *schedule_thread = 0;
    } else {
      sleeper_iterator = sem->sleeper_list_start_;

      while(*sleeper_iterator != 0){
        //printf("Iterating through sleeper list %p %zx\n", sleeper_iterator, *sleeper_iterator);
        sleeper_iterator = (size_t*)*sleeper_iterator;
      }

      *sleeper_iterator = (size_t)thread_identification_pointer;
      *thread_identification_pointer = 0;

      schedule_thread = thread_identification_pointer;
      schedule_thread++;
      pthread_spin_unlock(&sem->semaphore_lock_);
      *schedule_thread = 0;
    }
    sched_yield();
    pthread_spin_lock(&sem->semaphore_lock_);
    //printf("Lock Status: %u\n", mutex->lock_status);
  }

  sem->counter_--;

  pthread_spin_unlock(&sem->semaphore_lock_);

  return 0;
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
  if (sem == 0 || sem->init_ != 0 || value > SEM_VALUE_MAX){
    return -1;
  }

  pthread_spin_init(&sem->semaphore_lock_, 0);
  pthread_spin_lock(&sem->semaphore_lock_);
  sem->counter_ = value;
  sem->sleeper_list_start_ = 0;
  sem->init_ = 1;
  pthread_spin_unlock(&sem->semaphore_lock_);
  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_destroy(sem_t *sem)
{
  if (sem == 0 || sem->init_ != 1){
    return -1;
  }
  pthread_spin_lock(&sem->semaphore_lock_);
  if (sem->sleeper_list_start_ != 0){
    pthread_spin_unlock(&sem->semaphore_lock_);
    return -1;
  }

  sem->init_ = 0;
  sem->sleeper_list_start_ = 0;
  sem->counter_ = 0;
  pthread_spin_unlock(&sem->semaphore_lock_);
  pthread_spin_destroy(&sem->semaphore_lock_);

  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int sem_post(sem_t *sem)
{

  size_t rbp_iterator;
  size_t* thread_identification_pointer;
  size_t* thread_to_wake_up;

  if (sem == 0 || sem->init_ != 1){
    return -1;
  }

  pthread_spin_lock(&sem->semaphore_lock_);

  sem->counter_++;

  if (sem->sleeper_list_start_ != 0){
    thread_to_wake_up = sem->sleeper_list_start_;
    sem->sleeper_list_start_ = (size_t*)*sem->sleeper_list_start_;
    thread_to_wake_up++;
    while(*thread_to_wake_up == 1){
      sched_yield();
    }
    *thread_to_wake_up = 1;
  }

  pthread_spin_unlock(&sem->semaphore_lock_);
  return 0;
}


