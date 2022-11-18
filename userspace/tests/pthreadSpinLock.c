#include <stdio.h>
#include "pthread.h"
#include "assert.h"
#include "./tests/test-suite.h"

#define THREADCOUNT 200
#define SIMPLE_INCREASE "SIMPLE GLOBAL VARIABLE INC. TEST"
#define KILL_PROCESS_WHILE_SPIN_LOCKED "KILL THE PROCESS WHILE SPIN IS LOCKED TEST"
#define EXEC_WHILE_SPIN_LOCKED "EXEC WHILE SPIN IS LOCKED TEST"
#define FORK_WHILE_SPIN_LOCKED "FORK WHILE SPIN IS LOCKED TEST"

#define INIT_LOCK_TWICE "INIT LOCK TWICE TEST"
#define DELETE_LOCK_TWICE "DELETE LOCK TWICE TEST"
#define LOCK_AFTER_DELETE "LOCK AFTER DELETE TEST"
#define LOCK_BEFORE_INIT "LOCK BEFORE INIT TEST"
#define INIT_DELETED_LOCK "INIT DELETED LOCK TEST"

int global = 0;

pthread_spinlock_t first_lock;

void increaseGlobal();
void simpleIncreaseTest();
void killProcessTest();
void holdingLockOnExec();
void lockAndHoldSpin();
void holdingLockOnFork();

void initLockTwice();
void deleteLockTwice();
void lockAfterDelete();
void lockBeforeInit();
void initDeletedLock();

int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  //simpleIncreaseTest();
  //killProcessTest();
  //holdingLockOnExec();
  //holdingLockOnFork();

  //initLockTwice();
  //deleteLockTwice();
  //lockAfterDelete();
  //lockBeforeInit();
  //initDeletedLock();
}

void simpleIncreaseTest(){
  DEBUG(SIMPLE_INCREASE, "Starting Test\n");
  pthread_t threadList[THREADCOUNT];
  void* retVal;
  pthread_spin_init(&first_lock, NULL);
  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  }

  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_join(threadList[i], &retVal);
    //printf("Join retVal: %d\n", pthread_join(threadList[i], NULL));
  }
  pthread_spin_destroy(&first_lock);
  DEBUG(SIMPLE_INCREASE, "Test finished\n");
}

void increaseGlobal()
{
  pthread_spin_lock(&first_lock);
  for ( int i = 0; i < 10000000; i++ )
  {
    global = global + 1;
  }
  ASSERT_TRUE(global == 10000000, SIMPLE_INCREASE);
  global = 0;
  pthread_spin_unlock(&first_lock);
}

void lockAndHoldSpin(){
  printf( "Wainting for Lock\n");
  pthread_spin_lock(&first_lock);
}

void killProcessTest(){
  DEBUG(KILL_PROCESS_WHILE_SPIN_LOCKED, "Starting Test - This should always be executed as last test!!\n");
  pthread_t t1;
  pthread_spin_init(&first_lock, NULL);
  pthread_spin_lock(&first_lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldSpin, NULL);
  for ( int i = 0; i < 1000000000; i++ ){}
  DEBUG(KILL_PROCESS_WHILE_SPIN_LOCKED, "Destroying Process\n");
}

void holdingLockOnExec(){
  DEBUG(EXEC_WHILE_SPIN_LOCKED, "Starting Test - This should always be executed as last test!!\n");
  pthread_t t1;
  pthread_spin_init(&first_lock, NULL);
  pthread_spin_lock(&first_lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldSpin, NULL);
  for ( int i = 0; i < 1000000000; i++ ){}
  execv("/usr/simplePrint.sweb", NULL);
}

void holdingLockOnFork(){
  DEBUG(FORK_WHILE_SPIN_LOCKED, "Starting Test - This should always be executed as last test!!\n");
  pthread_t t1;
  pthread_spin_init(&first_lock, NULL);
  pthread_spin_lock(&first_lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&lockAndHoldSpin, NULL);
  for ( int i = 0; i < 1000000000; i++ ){}
  fork();
  DEBUG(FORK_WHILE_SPIN_LOCKED, "Process Exiting\n");
}

void initLockTwice(){
  DEBUG(INIT_LOCK_TWICE, "Starting Test\n");

  ASSERT_TRUE(pthread_spin_init(&first_lock, NULL) == 0, "FIRST INIT FAILED");
  ASSERT_TRUE(pthread_spin_init(&first_lock, NULL) == -1, "SECOND INIT DID NOT RETURN -1");
}

void deleteLockTwice(){
  DEBUG(DELETE_LOCK_TWICE, "Starting Test\n");
  pthread_spin_init(&first_lock, NULL);

  ASSERT_TRUE(pthread_spin_destroy(&first_lock) == 0, "FIRST DELETE FAILED");
  ASSERT_TRUE(pthread_spin_destroy(&first_lock) == -1, "SECOND DELETE DID NOT RETURN -1");
}

void lockAfterDelete(){
  DEBUG(LOCK_AFTER_DELETE, "Starting Test\n");
  pthread_spin_init(&first_lock, NULL);
  pthread_spin_destroy(&first_lock);
  ASSERT_TRUE(pthread_spin_lock(&first_lock) == -1, "LOCKING INVALID");
}

void lockBeforeInit(){
  DEBUG(LOCK_BEFORE_INIT, "Starting Test\n");
  ASSERT_TRUE(pthread_spin_lock(&first_lock) == -1, "LOCKING INVALID");
}

void initDeletedLock(){
  DEBUG(INIT_DELETED_LOCK, "Starting Test\n");
  pthread_spin_init(&first_lock, NULL);
  pthread_spin_destroy(&first_lock);

  ASSERT_TRUE(pthread_spin_init(&first_lock, NULL) == 0, "INIT FAILED");
  ASSERT_TRUE(pthread_spin_lock(&first_lock) == 0, "LOCKING FAILED");
  ASSERT_TRUE(pthread_spin_unlock(&first_lock) == 0, "UNLOCKING FAILED");
}