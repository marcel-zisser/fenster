#include <stdio.h>
#include "pthread.h"
#include "semaphore.h"
#include "assert.h"
#include "./tests/test-suite.h"

#define THREADCOUNT 10
#define SIMPLE_SIGNAL "SIMPLE SIGNAL TEST"
#define SIMPLE_BROADCAST "SIMPLE BROADCAST TEST"

int global = 0;

pthread_cond_t cond;
pthread_mutex_t mutex;

void waitAndExit();
void waitAndPrint();
void simpleBroadcastTest();
void simpleSignalTest();


int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  //simpleSignalTest();
  simpleBroadcastTest();
}

void simpleSignalTest(){
  DEBUG(SIMPLE_SIGNAL, "Starting Test\n");
  pthread_t threadList[THREADCOUNT];
  pthread_mutex_init(&mutex, NULL);
  pthread_cond_init(&cond, NULL);
  void* retVal;

  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threadList[i], NULL, (void*(*)(void*))&waitAndExit, NULL);
  }

  for ( int i = 0; i < 1000000000; i++ ){}

  pthread_cond_signal(&cond);

  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_join(threadList[i], &retVal);
    //printf("Join retVal: %d\n", pthread_join(threadList[i], NULL));
  }

  pthread_cond_destroy(&cond);
  DEBUG(SIMPLE_SIGNAL, "Test finished\n");
}

void waitAndExit()
{
  pthread_mutex_lock(&mutex);
  pthread_cond_wait(&cond, &mutex);

  DEBUG(SIMPLE_SIGNAL, "Got through Condition - will exit process now\n");
  exit(0);
}

void simpleBroadcastTest(){
  DEBUG(SIMPLE_SIGNAL, "Starting Test\n");
  pthread_t threadList[THREADCOUNT];
  pthread_mutex_init(&mutex, NULL);
  pthread_cond_init(&cond, NULL);
  void* retVal;

  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threadList[i], NULL, (void*(*)(void*))&waitAndPrint, NULL);
  }

  for ( int i = 0; i < 1000000000; i++ ){}

  pthread_cond_broadcast(&cond);

  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_join(threadList[i], &retVal);
    //printf("Join retVal: %d\n", pthread_join(threadList[i], NULL));
  }

  pthread_cond_destroy(&cond);
  DEBUG(SIMPLE_SIGNAL, "Test finished\n");
}

void waitAndPrint()
{
  pthread_mutex_lock(&mutex);
  pthread_cond_wait(&cond, &mutex);

  DEBUG(SIMPLE_SIGNAL, "Got through Condition\n");
}
