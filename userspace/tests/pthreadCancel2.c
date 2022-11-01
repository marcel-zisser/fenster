//
// Created by nico on 01.11.22.
//

#define NUM_THREADS 10

#include "stdio.h"
#include "pthread.h"

pthread_spinlock_t thread_lock;

int counter = 0;

void fun()
{
  int oldtype;
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, &oldtype);
  pthread_spin_lock(&thread_lock);
}

int main()
{
  pthread_t threads[NUM_THREADS];
  void* retVal;
  pthread_spin_init(&thread_lock, PTHREAD_PROCESS_PRIVATE);


  pthread_spin_lock(&thread_lock);
  for (int i = 0; i < NUM_THREADS; i++)
  {
    pthread_create(&threads[i], 0, (void*(*)(void*))&fun, 0);
  }

  printf("Threads created - press to destroy\n");
  getchar();

  for (int i = 0; i < NUM_THREADS/2; i++)
  {
    pthread_cancel(threads[i]);
  }
  printf("Threads cancelled - press to exit\n");
  getchar();

  return 0;
}