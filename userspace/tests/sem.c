//
// Created by nico on 15.11.22.
//
#include <stdio.h>
#include "pthread.h"
#include "semaphore.h"
#include "assert.h"
#include "./tests/test-suite.h"

#define THREADCOUNT 200
#define SIMPLE_INCREASE "SIMPLE GLOBAL VARIABLE INCR TEST"

int global = 0;

sem_t sema;

void increaseGlobal();
void simpleIncreaseTest();


int main()
{
  simpleIncreaseTest();
}

void simpleIncreaseTest(){
  DEBUG(SIMPLE_INCREASE, "Starting Test\n");
  pthread_t threadList[THREADCOUNT];
  void* retVal;
  sem_init(&sema, 0, 1);
  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  }

  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_join(threadList[i], &retVal);
    //printf("Join retVal: %d\n", pthread_join(threadList[i], NULL));
  }

  DEBUG(SIMPLE_INCREASE, "Test finished\n");
}

void increaseGlobal()
{
  sem_wait(&sema);
  DEBUG(SIMPLE_INCREASE, "Got through Semaphore\n");
  for ( int i = 0; i < 10000000; i++ )
  {
    global = global + 1;
  }
  ASSERT_TRUE(global == 10000000, SIMPLE_INCREASE);
  global = 0;
  sem_post(&sema);
}
