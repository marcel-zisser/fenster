//
// Created by marcel on 14.10.22.
//

#include "pthread.h"
#include "stdio.h"
#include "assert.h"

pthread_spinlock_t lock;

void fun()
{
  pthread_spin_lock(&lock);
  pthread_spin_unlock(&lock);
  printf("[FUNCTION] Cancellation is now enabled. This text should never be shown.\n");
  assert(0 && "Should never reach this point, since it should be cancelled in the write syscall.");
}

int main()
{
  pthread_t thread;
  void* retval;

  pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE);

  pthread_spin_lock(&lock);
  pthread_create(&thread, NULL, (void*(*)(void*))&fun, NULL);
  pthread_cancel(thread);
  pthread_spin_unlock(&lock);

  pthread_join(thread, &retval);
  printf("[MAIN] Return value from thread: %p\n", retval);
  pthread_spin_destroy(&lock);
  assert(retval == PTHREAD_CANCELED);
}