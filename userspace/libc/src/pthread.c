#include "pthread.h"
#include "sys/syscall.h"
#include "stdio.h"
#include "sched.h"

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg)
{
  *thread = *thread;
  return __syscall(sc_pthread_create, (size_t)thread, (size_t)attr, (size_t)start_routine, (size_t)arg, (size_t)&pthread_wrapper);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr)
{
  if (mutex == 0 || mutex->init != 0){
    return -1;
  }

  pthread_spin_init(&mutex->mutex_lock, 0);
  pthread_spin_lock(&mutex->mutex_lock);
  mutex->lock_status = 0;
  mutex->sleeper_list_start = 0;
  mutex->thread_pointer = 0;
  mutex->init = 1;
  pthread_spin_unlock(&mutex->mutex_lock);
  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
void pthread_exit(void *value_ptr)
{
  __syscall(sc_pthread_exit, (size_t)value_ptr, 0, 0, 0, 0);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_cancel(pthread_t thread)
{
  return __syscall(sc_pthread_cancel, (size_t)thread, 0x00, 0x00, 0x00, 0x00);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_setcancelstate(int state, int *oldstate)
{
    return __syscall(sc_pthread_setcancelstate, (size_t)state, (size_t)oldstate, 0x00, 0x00, 0x00);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_setcanceltype(int type, int *oldtype)
{
    return __syscall(sc_pthread_setcanceltype, (size_t)type, (size_t)oldtype, 0x00, 0x00, 0x00);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_join(pthread_t thread, void **value_ptr)
{
  return __syscall(sc_pthread_join, thread, (size_t) value_ptr, 0x00, 0x00, 0x00);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_detach(pthread_t thread)
{
  return __syscall(sc_pthread_detach, thread, 0x00, 0x00, 0x00, 0x00);
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
  if (mutex == 0 || mutex->init != 1){
    return -1;
  }
  pthread_spin_lock(&mutex->mutex_lock);
  if (mutex->lock_status != 0 || mutex->sleeper_list_start != 0){
    pthread_spin_unlock(&mutex->mutex_lock);
    return -1;
  }

  mutex->init = 0;
  mutex->sleeper_list_start = 0;
  mutex->thread_pointer = 0;
  mutex->lock_status = 0;
  pthread_spin_unlock(&mutex->mutex_lock);
  pthread_spin_destroy(&mutex->mutex_lock);

  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_mutex_lock(pthread_mutex_t *mutex)
{
  size_t rbp_iterator;
  size_t* thread_identification_pointer;
  size_t* sleeper_iterator;
  size_t* schedule_thread;

  //printf("ENTERING LOCK\n");

  if (mutex == 0 || mutex->init != 1){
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

  pthread_spin_lock(&mutex->mutex_lock);

  if (thread_identification_pointer == mutex->thread_pointer){
    pthread_spin_unlock(&mutex->mutex_lock);
    return -1;
  }

  while (mutex->lock_status == 1){
    if (mutex->sleeper_list_start == 0) {
      mutex->sleeper_list_start = thread_identification_pointer;
      *mutex->sleeper_list_start = 0;
      //printf("%p %lu\n", mutex->sleeper_list_start, *mutex->sleeper_list_start);

      schedule_thread = thread_identification_pointer;
      schedule_thread++;
      pthread_spin_unlock(&mutex->mutex_lock);
      *schedule_thread = 0;
    } else {
      sleeper_iterator = mutex->sleeper_list_start;

      while(*sleeper_iterator != 0){
        //printf("Iterating through sleeper list %p %zx\n", sleeper_iterator, *sleeper_iterator);
        sleeper_iterator = (size_t*)*sleeper_iterator;
      }

      *sleeper_iterator = (size_t)thread_identification_pointer;
      *thread_identification_pointer = 0;

      schedule_thread = thread_identification_pointer;
      schedule_thread++;
      pthread_spin_unlock(&mutex->mutex_lock);
      *schedule_thread = 0;
    }
    sched_yield();
    pthread_spin_lock(&mutex->mutex_lock);
    //printf("Lock Status: %u\n", mutex->lock_status);
  }

  mutex->thread_pointer = thread_identification_pointer;
  mutex->lock_status = 1;

  /*sleeper_iterator = mutex->sleeper_list_start;
  if (sleeper_iterator != 0){
    while(*sleeper_iterator != 0){
      printf("Iterating through sleeper list %p %zx\n", sleeper_iterator, *sleeper_iterator);
      sleeper_iterator = (size_t*)*sleeper_iterator;
    }
  }*/


  pthread_spin_unlock(&mutex->mutex_lock);

  return 0;
}


int pthread_mutex_trylock(pthread_mutex_t *mutex){
  size_t rbp_iterator;
  size_t* thread_identification_pointer;

  if (mutex == 0 || mutex->init != 1){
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

  pthread_spin_lock(&mutex->mutex_lock);

  if (mutex->lock_status == 1){
    pthread_spin_unlock(&mutex->mutex_lock);
    return -1;
  }

  mutex->thread_pointer = thread_identification_pointer;
  mutex->lock_status = 1;

  pthread_spin_unlock(&mutex->mutex_lock);

  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
  size_t rbp_iterator;
  size_t* thread_identification_pointer;
  size_t* thread_to_wake_up;

  if (mutex == 0 || mutex->init != 1){
    return -1;
  }

  //moving rbp into i
  asm ("mov %%rbp, %0\n\t"
          : "=r" (rbp_iterator));

  //jumping from bp to bp to get to the start of the stack
  pthread_spin_lock(&mutex->mutex_lock);
  while(rbp_iterator != 0) {
    thread_identification_pointer = (size_t*) rbp_iterator;
    if (mutex->thread_pointer == thread_identification_pointer){
      break;
    }
    rbp_iterator = *thread_identification_pointer;
  }

  if (mutex->lock_status == 0 || mutex->thread_pointer != thread_identification_pointer){
    pthread_spin_unlock(&mutex->mutex_lock);
    return -1;
  }
  if (mutex->lock_status == 1 && mutex->thread_pointer == thread_identification_pointer){
    //printf("Releasing Mutex\n");
    mutex->lock_status = 0;
    mutex->thread_pointer = 0;
    *thread_identification_pointer = 0;

    if (mutex->sleeper_list_start != 0){
      thread_to_wake_up = mutex->sleeper_list_start;
      mutex->sleeper_list_start = (size_t*)*mutex->sleeper_list_start;
      thread_to_wake_up++;
      while(*thread_to_wake_up == 1){
        sched_yield();
      }
      *thread_to_wake_up = 1;
    }
  }
  pthread_spin_unlock(&mutex->mutex_lock);
  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr)
{
  if (cond == 0 || cond->init_ != 0){
    return -1;
  }

  pthread_spin_init(&cond->cond_lock_, 0);
  pthread_spin_lock(&cond->cond_lock_);
  cond->sleeper_list_start_ = 0;
  cond->init_ = 1;
  pthread_spin_unlock(&cond->cond_lock_);
  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_cond_destroy(pthread_cond_t *cond)
{
  if (cond == 0 || cond->init_ != 1){
    return -1;
  }
  pthread_spin_lock(&cond->cond_lock_);
  if (cond->sleeper_list_start_ != 0){
    pthread_spin_unlock(&cond->cond_lock_);
    return -1;
  }

  cond->init_ = 0;
  cond->sleeper_list_start_ = 0;
  pthread_spin_unlock(&cond->cond_lock_);
  pthread_spin_destroy(&cond->cond_lock_);

  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_cond_signal(pthread_cond_t *cond)
{
  size_t rbp_iterator;
  size_t* thread_identification_pointer;
  size_t* thread_to_wake_up;

  if (cond == 0 || cond->init_ != 1){
    return -1;
  }

  pthread_spin_lock(&cond->cond_lock_);

  if (cond->sleeper_list_start_ != 0){
    thread_to_wake_up = cond->sleeper_list_start_;
    cond->sleeper_list_start_ = (size_t*)*cond->sleeper_list_start_;
    thread_to_wake_up++;
    while(*thread_to_wake_up == 1){
      sched_yield();
    }
    *thread_to_wake_up = 1;
  }

  pthread_spin_unlock(&cond->cond_lock_);
  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_cond_broadcast(pthread_cond_t *cond)
{
  size_t* thread_identification_pointer;
  size_t* sleeper_iterator;

  if (cond == 0 || cond->init_ != 1){
    return -1;
  }

  pthread_spin_lock(&cond->cond_lock_);

  if (cond->sleeper_list_start_ != 0){

    sleeper_iterator = cond->sleeper_list_start_;

    while(sleeper_iterator != 0){
      //printf("Iterating through sleeper list %p %zx\n", sleeper_iterator, *sleeper_iterator);
      thread_identification_pointer = sleeper_iterator;
      sleeper_iterator = (size_t*)*sleeper_iterator;

      *thread_identification_pointer = 0;
      thread_identification_pointer++;
      while(*thread_identification_pointer == 1){
        sched_yield();
      }
      *thread_identification_pointer = 1;
    }
  }
  cond->sleeper_list_start_ = 0;
  pthread_spin_unlock(&cond->cond_lock_);
  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex)
{
  size_t rbp_iterator;
  size_t* thread_identification_pointer;
  size_t* sleeper_iterator;
  size_t* schedule_thread;


  if (cond == 0 || cond->init_ != 1 || mutex->lock_status == 0){
    return -1;
  }

  pthread_mutex_unlock(mutex);

  //moving rbp into i
  asm ("mov %%rbp, %0\n\t"
          : "=r" (rbp_iterator));

  //jumping from bp to bp to get to the start of the stack
  while(rbp_iterator != 0) {
    thread_identification_pointer = (size_t*) rbp_iterator;
    rbp_iterator = *thread_identification_pointer;
  }

  pthread_spin_lock(&cond->cond_lock_);

  if (cond->sleeper_list_start_ == 0) {
    cond->sleeper_list_start_ = thread_identification_pointer;
    *cond->sleeper_list_start_ = 0;
    //printf("%p %lu\n", mutex->sleeper_list_start, *mutex->sleeper_list_start);

    schedule_thread = thread_identification_pointer;
    schedule_thread++;
    pthread_spin_unlock(&cond->cond_lock_);
    *schedule_thread = 0;
  } else {
    sleeper_iterator = cond->sleeper_list_start_;

    while(*sleeper_iterator != 0){
      //printf("Iterating through sleeper list %p %zx\n", sleeper_iterator, *sleeper_iterator);
      sleeper_iterator = (size_t*)*sleeper_iterator;
    }

    *sleeper_iterator = (size_t)thread_identification_pointer;
    *thread_identification_pointer = 0;

    schedule_thread = thread_identification_pointer;
    schedule_thread++;
    pthread_spin_unlock(&cond->cond_lock_);
    *schedule_thread = 0;
  }
  sched_yield();

  pthread_mutex_lock(mutex);

  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_spin_destroy(pthread_spinlock_t *lock)
{
    if (lock && lock->init == 1)
    {
        lock->init = 0;
        lock->lock_status = 0;
        lock->pshared = -1;
        return 0;
    }
    return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_spin_init(pthread_spinlock_t *lock, int pshared)
{
  if (lock->init == 0 && (pshared == PTHREAD_PROCESS_PRIVATE || pshared == PTHREAD_PROCESS_SHARED))
  {
      lock->init = 1;
      lock->lock_status = 0;
      lock->pshared = pshared;
      return 0;
  }
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_spin_lock(pthread_spinlock_t *lock)
{
    if (lock->init == 0)
    {
        return -1;
    }

    size_t old_val = 1;
    do
    {
        asm("lock xchg %0,%1"
                : "=r" (old_val)
                : "m" (lock->lock_status), "0" (old_val)
                : "memory");
    } while(old_val == 1);

    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_spin_trylock(pthread_spinlock_t *lock)
{
  if (lock->init == 0)
  {
    return -1;
  }

  size_t old_val = 1;

  asm("lock xchg %0,%1"
    : "=r" (old_val)
    : "m" (lock->lock_status), "0" (old_val)
    : "memory");

  if(old_val == 1)
    return -1;

  return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_spin_unlock(pthread_spinlock_t *lock)
{
  if (lock->init == 1)
  {
    int old_val = 0;
    asm("lock xchg %0,%1"
            : "=r" (old_val)
            : "m" (lock->lock_status), "0" (old_val)
            : "memory");
    if(old_val == 0)
      return -1;
    return 0;
  }
  return -1;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_init(pthread_attr_t *attr)
{
    // Boolean like attributes
    attr->detach_state = PTHREAD_CREATE_JOINABLE;
    attr->scope = PTHREAD_SCOPE_SYSTEM;
    attr->inherit_scheduler = PTHREAD_INHERIT_SCHED;

    attr->sched_policy = SCHED_OTHER;

    // Stack attributes
    attr->stacksize = PTHREAD_STACK_MIN;
    attr->stackaddr = (void*)0x0;
    attr->guardsize = 4096;

    attr->exitfunc = 0;
    attr->sched_param.sched_priority = 0;
    attr->init = 1;

    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_destroy(pthread_attr_t *attr)
{
    if (!attr)
    {
        return -1;
    }

    attr->init = 0;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate)
{
    if (detachstate != PTHREAD_CREATE_JOINABLE && detachstate != PTHREAD_CREATE_DETACHED)
    {
        return -1;
    }

    attr->detach_state = detachstate;

    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *detachstate)
{
    *detachstate = attr->detach_state;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setscope(pthread_attr_t *attr, int scope)
{
    // Linux doesn't support PTHREAD_SCOPE_PROCESS so for now we won't either
    if (scope != PTHREAD_SCOPE_SYSTEM)
    {
        return -1;
    }

    attr->scope = scope;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getscope(const pthread_attr_t *attr, int *scope)
{
    *scope = attr->scope;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched)
{
    if (inheritsched != PTHREAD_INHERIT_SCHED && inheritsched != PTHREAD_EXPLICIT_SCHED)
    {
        return -1;
    }

    attr->inherit_scheduler = inheritsched;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getinheritsched(const pthread_attr_t *attr, int *inheritsched)
{
    *inheritsched = attr->inherit_scheduler;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setschedparam(pthread_attr_t *attr, const struct sched_param *param)
{
    if (attr->sched_policy == SCHED_OTHER)
    {
        return -1;
    }

    attr->sched_param = *param;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getschedparam(const pthread_attr_t *attr, struct sched_param *param)
{
    *param = attr->sched_param;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setschedpolicy(pthread_attr_t *attr, int policy)
{
    if (policy != SCHED_FIFO && policy != SCHED_RR && policy != SCHED_OTHER)
    {
        return -1;
    }

    attr->sched_policy = policy;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getschedpolicy(const pthread_attr_t *attr, int *policy)
{
    *policy = attr->sched_policy;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setstack(pthread_attr_t *attr, void *stackaddr, size_t stacksize)
{
    if (stacksize < PTHREAD_STACK_MIN)
    {
        return -1;
    }

    attr->stackaddr = stackaddr;
    attr->stacksize = stacksize;

    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getstack(const pthread_attr_t *attr, void **stackaddr, size_t *stacksize)
{
    *stackaddr = attr->stackaddr;
    *stacksize = attr->stacksize;

    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setstackaddr(pthread_attr_t *attr, void *stackaddr)
{
    attr->stackaddr = stackaddr;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getstackaddr(const pthread_attr_t *attr, void **stackaddr)
{
    *stackaddr = attr->stackaddr;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize)
{
    if (stacksize < PTHREAD_STACK_MIN)
    {
        return -1;
    }

    attr->stacksize = stacksize;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *stacksize)
{
    *stacksize = attr->stacksize;
    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_setguardsize(pthread_attr_t *attr, size_t guardsize)
{
    if (!attr)
    {
        return -1;
    }

    attr->guardsize = guardsize;

    return 0;
}

/**
 * function stub
 * posix compatible signature - do not change the signature!
 */
int pthread_attr_getguardsize(const pthread_attr_t *attr, size_t *guardsize)
{
    if (!attr || !guardsize)
    {
        return -1;
    }

    *guardsize = attr->guardsize;

    return 0;
}

void pthread_wrapper(void*(*start_routine)(void*), void* arg){
  pthread_exit((*start_routine)(arg));
}