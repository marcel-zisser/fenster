#include <stdio.h>
#include "pthread.h"
#include "semaphore.h"
#include "assert.h"
#include "./tests/test-suite.h"

#define THREADCOUNT 200
#define SIMPLE_INCREASE "SIMPLE GLOBAL VARIABLE INCR TEST"
#define HIGH_SEMAPHORE_VALUE "Semaphore value > 1"

#define INIT_SEM_TWICE "INIT SEM TWICE TEST"
#define DELETE_SEM_TWICE "DELETE SEM TWICE TEST"
#define WAIT_AFTER_DELETE "WAIT AFTER DELETE TEST"
#define WAIT_BEFORE_INIT "WAIT BEFORE INIT TEST"

int global = 0;

sem_t sema;

void increaseGlobal();
void simpleIncreaseTest();
void highSemaphoreValue();

void initSemTwice();
void deleteSemTwice();
void waitAfterDelete();
void waitBeforeInit();



int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  //simpleIncreaseTest();
  //highSemaphoreValue();

  //initSemTwice();
  //deleteSemTwice();
  //waitAfterDelete();
  waitBeforeInit();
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
  for ( int i = 0; i < 10000000; i++ )
  {
    global = global + 1;
  }
  ASSERT_TRUE(global == 10000000, SIMPLE_INCREASE);
  global = 0;
  sem_post(&sema);
}

void highSemaphoreValue(){
  DEBUG(HIGH_SEMAPHORE_VALUE, "Starting Test - THIS SHOULD FAIL!!!!!!!\n");
  sleep(1);
  pthread_t threadList[THREADCOUNT];
  void* retVal;
  sem_init(&sema, 0, 100);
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

void initSemTwice(){
  DEBUG(INIT_SEM_TWICE, "Starting Test\n");

  ASSERT_TRUE(sem_init(&sema, NULL, 1) == 0, "FIRST INIT FAILED");
  ASSERT_TRUE(sem_init(&sema, NULL, 1) == -1, "SECOND INIT DID NOT RETURN -1");
}

void deleteSemTwice(){
  DEBUG(DELETE_SEM_TWICE, "Starting Test\n");
  sem_init(&sema, NULL, 1);

  ASSERT_TRUE(sem_destroy(&sema) == 0, "FIRST DELETE FAILED");
  ASSERT_TRUE(sem_destroy(&sema) == -1, "SECOND DELETE DID NOT RETURN -1");
}

void waitAfterDelete(){
  DEBUG(WAIT_AFTER_DELETE, "Starting Test\n");
  sem_init(&sema, NULL, 1);
  sem_destroy(&sema);
  ASSERT_TRUE(sem_wait(&sema)== -1, "LOCKING INVALID");
}

void waitBeforeInit(){
  DEBUG(WAIT_BEFORE_INIT, "Starting Test\n");
  ASSERT_TRUE(sem_wait(&sema) == -1, "LOCKING INVALID");
}