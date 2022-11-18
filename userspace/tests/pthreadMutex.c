#include <stdio.h>
#include "pthread.h"
#include "assert.h"
#include "./tests/test-suite.h"

#define THREADCOUNT 200
#define SIMPLE_INCREASE "SIMPLE GLOBAL VARIABLE INC. TEST"
#define KILL_PROCESS_WHILE_MUTEX_LOCKED "KILL THE PROCESS WHILE MUTEX IS LOCKED TEST"
#define EXEC_WHILE_MUTEX_LOCKED "EXEC WHILE MUTEX IS LOCKED TEST"
#define FORK_WHILE_MUTEX_LOCKED "FORK WHILE MUTEX IS LOCKED TEST"

#define INIT_LOCK_TWICE "INIT LOCK TWICE TEST"
#define DELETE_LOCK_TWICE "DELETE LOCK TWICE TEST"
#define LOCK_AFTER_DELETE "LOCK AFTER DELETE TEST"
#define LOCK_BEFORE_INIT "LOCK BEFORE INIT TEST"
#define INVALID_UNLOCK_TEST "INVALID UNLOCK TEST"
#define INIT_DELETED_LOCK "INIT DELETED LOCK TEST"
#define TRY_LOCK_TEST "TRY LOCK TEST"
#define MULTIPLE_MUTEXES "MULTIPLE MUTEXES TEST"
#define DOUBLE_LOCK_TEST "DOUBLE LOCK TEST"

#define LONG_MUTEX_TEST "LONGER MUTEX TEST"

int global = 0;

pthread_mutex_t first_lock;
pthread_mutex_t second_lock;

void increaseGlobal();
void simpleIncreaseTest();
void killProcessTest();
void holdingLockOnExec();
void lockAndHoldMutex();
void holdingLockOnFork();

void initLockTwice();
void deleteLockTwice();
void lockAfterDelete();
void lockBeforeInit();
void invalidUnlock();
void initDeletedLock();
void trylockTest();
void multipleMutexesTest();
void doubleLockTest();

void longMutexTestcase();
void threadAction();

int main()
{
  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  // simpleIncreaseTest();
  // killProcessTest();
  // holdingLockOnExec();
  // holdingLockOnFork();

  // initLockTwice();
  // deleteLockTwice();
  // lockAfterDelete();
  // lockBeforeInit();
  // invalidUnlock();
  // initDeletedLock();
  // trylockTest();
  // multipleMutexesTest();

  // longMutexTestcase();

  doubleLockTest();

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
  printf( "Waiting for Lock\n");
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

void holdingLockOnFork(){
  DEBUG(FORK_WHILE_MUTEX_LOCKED, "Starting Test - This should always be executed as last test!!\n");
  pthread_t t1;
  pthread_mutex_init(&first_lock, NULL);
  pthread_mutex_lock(&first_lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldMutex, NULL);
  for ( int i = 0; i < 1000000000; i++ ){}
  fork();
  DEBUG(FORK_WHILE_MUTEX_LOCKED, "Process Exiting\n");
}

void initLockTwice(){
  DEBUG(INIT_LOCK_TWICE, "Starting Test\n");

  ASSERT_TRUE(pthread_mutex_init(&first_lock, NULL) == 0, "FIRST INIT FAILED");
  ASSERT_TRUE(pthread_mutex_init(&first_lock, NULL) == -1, "SECOND INIT DID NOT RETURN -1");
}

void deleteLockTwice(){
  DEBUG(DELETE_LOCK_TWICE, "Starting Test\n");
  pthread_mutex_init(&first_lock, NULL);

  ASSERT_TRUE(pthread_mutex_destroy(&first_lock) == 0, "FIRST DELETE FAILED");
  ASSERT_TRUE(pthread_mutex_destroy(&first_lock) == -1, "SECOND DELETE DID NOT RETURN -1");
}

void lockAfterDelete(){
  DEBUG(LOCK_AFTER_DELETE, "Starting Test\n");
  pthread_mutex_init(&first_lock, NULL);
  pthread_mutex_destroy(&first_lock);
  ASSERT_TRUE(pthread_mutex_lock(&first_lock) == -1, "LOCKING INVALID");
}

void lockBeforeInit(){
  DEBUG(LOCK_BEFORE_INIT, "Starting Test\n");
  ASSERT_TRUE(pthread_mutex_lock(&first_lock) == -1, "LOCKING INVALID");
}

void invalidUnlock(){
  DEBUG(INVALID_UNLOCK_TEST, "Starting Test\n");
  pthread_t t1;
  pthread_mutex_init(&first_lock, NULL);
  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldMutex, NULL);


  for ( int i = 0; i < 1000000000; i++ ){}
  ASSERT_TRUE(pthread_mutex_unlock(&first_lock) == -1, "UNLOCKING INVALID");
}

void initDeletedLock(){
  DEBUG(INIT_DELETED_LOCK, "Starting Test\n");
  pthread_mutex_init(&first_lock, NULL);
  pthread_mutex_destroy(&first_lock);

  ASSERT_TRUE(pthread_mutex_init(&first_lock, NULL) == 0, "INIT FAILED");
  ASSERT_TRUE(pthread_mutex_lock(&first_lock) == 0, "LOCKING FAILED");
  ASSERT_TRUE(pthread_mutex_unlock(&first_lock) == 0, "UNLOCKING FAILED");
}

void trylockTest(){
  DEBUG(TRY_LOCK_TEST, "Starting Test\n");
  pthread_t t1;

  pthread_mutex_init(&first_lock, NULL);

  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldMutex, NULL);

  for ( int i = 0; i < 1000000000; i++ ){}

  ASSERT_TRUE(pthread_mutex_trylock(&first_lock) == -1, "LOCKING INVALID");
  ASSERT_TRUE(pthread_mutex_unlock(&first_lock) == -1, "UNLOCKING INVALID");

  //ASSERT_TRUE(pthread_mutex_trylock(&first_lock) == 0, "LOCKING INVALID");
  //ASSERT_TRUE(pthread_mutex_unlock(&first_lock) == 0, "UNLOCKING FAILED");
}

void deadlocktry()
{

  printf("Im in the function.\n");

  pthread_mutex_lock(&first_lock);
  pthread_mutex_lock(&second_lock);
  sleep(3);
  pthread_mutex_unlock(&second_lock);
  pthread_mutex_unlock(&first_lock);
}

void multipleMutexesTest()
{
  DEBUG(MULTIPLE_MUTEXES, "Starting Test\n");
  pthread_t threadList[THREADCOUNT];
  void* retVal;
  pthread_mutex_init(&first_lock, NULL);
  pthread_mutex_init(&second_lock, NULL);

  // I have no idea how to trigger the deadlock Michael told us about
  pthread_mutex_lock(&first_lock);
  pthread_create(&threadList[0], NULL, PTHREAD_FUNCTION_CAST(&deadlocktry), NULL);
  sleep(1);
  pthread_mutex_unlock(&first_lock);
  //sleep(1);
  pthread_mutex_lock(&second_lock);
  pthread_mutex_unlock(&second_lock);

  pthread_mutex_destroy(&first_lock);
  pthread_mutex_destroy(&second_lock);
  DEBUG(MULTIPLE_MUTEXES, "Test finished\n");
}


void longMutexTestcase(){
  DEBUG(LONG_MUTEX_TEST, "Starting Test\n");
  pthread_t threadList[THREADCOUNT];
  void* retVal;

  for (int round = 0; round < 5; round++){
    pthread_mutex_init(&first_lock, NULL);
    pthread_mutex_lock(&first_lock);
    for(int i = 0; i < THREADCOUNT; i++)
    {
      pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
    }

    for ( int i = 0; i < 1000000000; i++ ){}
    DEBUG(LONG_MUTEX_TEST, "Unlocking Mutex\n");
    pthread_mutex_unlock(&first_lock);

    for(int i = 0; i < THREADCOUNT; i++)
    {
      pthread_join(threadList[i], &retVal);
      //printf("Join retVal: %d\n", pthread_join(threadList[i], NULL));
    }
    pthread_mutex_destroy(&first_lock);
  }


  DEBUG(SIMPLE_INCREASE, "Test finished\n");
}

void doubleLockTest(){
  pthread_mutex_init(&first_lock, NULL);
  //pthread_mutex_init(&second_lock, NULL);

  ASSERT_TRUE(pthread_mutex_lock(&first_lock) == 0, "Locking Failed");
  ASSERT_TRUE(pthread_mutex_lock(&first_lock) == -1, "Locking Failed");
}