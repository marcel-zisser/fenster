//
// Created by nico on 10.11.22.
//
#include <stdio.h>
#include "pthread.h"
#include "assert.h"
#include "test-suite.h"

#define THREADCOUNT 100

int global = 0;

pthread_mutex_t first_lock;


void increaseGlobal()
{
  pthread_mutex_lock(&first_lock);
  for ( int i = 0; i < 10000000; i++ )
  {
    global = global + 1;
  }
  ASSERT_TRUE(global == 10000000, "Race-Condition detected");
  global = 0;
  printf("Yep 1\n");
  pthread_mutex_unlock(&first_lock);
}

int main()
{
  pthread_t threadList[THREADCOUNT];
  void* retVal;
  pthread_mutex_init(&first_lock, NULL);
  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  }

  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_join(threadList[i], &retVal);
    //printf("Join retVal: %d\n", pthread_join(threadList[i], NULL));
  }
  pthread_mutex_destroy(&first_lock);

  printf("[MAIN] Global is: %d\n", global);
}