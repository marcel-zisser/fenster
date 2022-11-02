//
// Created by marcel on 01.11.22.
//
#include "pthread.h"
#include "stdio.h"
#include "assert.h"

pthread_spinlock_t lock;

void async_fun()
{
  int oldtype = 0;
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);

  while(1)
  {
    oldtype++;
  }

}

int main()
{
  pthread_t thread;
  void* retval;

  pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE);
  pthread_spin_lock(&lock);
  pthread_create(&thread, NULL, (void*(*)(void*))&async_fun, NULL);
  pthread_cancel(thread);
  pthread_spin_unlock(&lock);

  pthread_join(thread, &retval);
  pthread_spin_destroy(&lock);
  printf("[MAIN] Return value from thread: %p\n", retval);
  assert(retval == PTHREAD_CANCELED);
}