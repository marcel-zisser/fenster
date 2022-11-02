//
// Created by marcel on 27.10.22.
//

#define NUM_THREADS 300

#include "stdio.h"
#include "pthread.h"

pthread_spinlock_t thread_lock;
pthread_spinlock_t counter_lock;

int counter = 0;

void fun()
{
  int thread_no;
  pthread_spin_lock(&counter_lock);
  thread_no = ++counter;
  printf("Entered thread No. %d\n", thread_no);
  pthread_spin_unlock(&counter_lock);
  pthread_spin_lock(&thread_lock);
  printf("Leaving thread No. %d\n", thread_no);
  pthread_spin_unlock(&thread_lock);
}

int main()
{
  pthread_t threads[NUM_THREADS];
  void* retVal;
  pthread_spin_init(&thread_lock, PTHREAD_PROCESS_PRIVATE);
  pthread_spin_init(&counter_lock, PTHREAD_PROCESS_PRIVATE);

  pthread_spin_lock(&thread_lock);
  for (int i = 0; i < NUM_THREADS; i++)
  {
    pthread_create(&threads[i], 0, (void*(*)(void*))&fun, 0);
  }

  pthread_spin_unlock(&thread_lock);
  for (int i = 0; i < NUM_THREADS; i++)
  {
    pthread_join(threads[i], &retVal);
  }

  return 0;
}