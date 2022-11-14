//
// Created by nico on 10.11.22.
//
#include <stdio.h>
#include "pthread.h"
#include "assert.h"
#include "test-suite.h"

#define THREADCOUNT 50
#define SIMPLE_INCREASE "SIMPLE GLOBAL VARIABLE INC. TEST"
#define KILL_PROCESS_WHILE_MUTEX_LOCKED "KILL THE PROCESS WHILE MUTEX IS LOCKED TEST"
#define EXEC_WHILE_MUTEX_LOCKED "EXEC WHILE MUTEX IS LOCKED TEST"

int global = 0;

pthread_mutex_t first_lock;

void increaseGlobal();
void simpleIncreaseTest();
void killProcessTest();
void holdingLockOnExec();
void lockAndHoldMutex();




int main()
{
  //simpleIncreaseTest();
  //killProcessTest();
  holdingLockOnExec();
}

void simpleIncreaseTest(){
  DEBUG(SIMPLE_INCREASE, "Starting Test\n");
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
  DEBUG(SIMPLE_INCREASE, "Test finished\n");
}

void increaseGlobal()
{
  pthread_mutex_lock(&first_lock);
  for ( int i = 0; i < 10000000; i++ )
  {
    global = global + 1;
  }
  ASSERT_TRUE(global == 10000000, SIMPLE_INCREASE);
  global = 0;
  pthread_mutex_unlock(&first_lock);
}

void lockAndHoldMutex(){
  printf( "Wainting for Lock\n");
  pthread_mutex_lock(&first_lock);
}

void killProcessTest(){
  DEBUG(KILL_PROCESS_WHILE_MUTEX_LOCKED, "Starting Test - This should always be executed as last test!!\n");
  pthread_t t1;
  pthread_mutex_init(&first_lock, NULL);
  pthread_mutex_lock(&first_lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldMutex, NULL);
  for ( int i = 0; i < 1000000000; i++ ){}
  DEBUG(KILL_PROCESS_WHILE_MUTEX_LOCKED, "Destroying Process\n");
}

void holdingLockOnExec(){
  DEBUG(EXEC_WHILE_MUTEX_LOCKED, "Starting Test - This should always be executed as last test!!\n");
  pthread_t t1;
  pthread_mutex_init(&first_lock, NULL);
  pthread_mutex_lock(&first_lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldMutex, NULL);
  for ( int i = 0; i < 1000000000; i++ ){}
  execv("/usr/simplePrint.sweb", NULL);
}