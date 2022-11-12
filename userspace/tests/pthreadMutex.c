//
// Created by nico on 10.11.22.
//
#include <stdio.h>
#include "pthread.h"
#include "assert.h"
#include "test-suite.h"

#define THREADCOUNT 200

int global = 0;
int check = 0;
pthread_mutex_t lock;

void increaseGlobal()
{
  //pthread_mutex_lock(&lock);
  printf("waiting\n");
  while (check!=1);
  global = global + 1;
  //printf("Increased global to: %d\n", global);
  //for (unsigned long long i = 0; i < 1000000000ULL; ++i){}
  //pthread_mutex_unlock(&lock);
}

int main()
{
  pthread_t threadList[THREADCOUNT];

  //pthread_mutex_init(&lock, NULL);
  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  }
  getchar();
  check = 1;
  for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_join(threadList[i], NULL);
    //printf("Join retVal: %d\n", pthread_join(threadList[i], NULL));
  }

  //pthread_mutex_destroy(&lock);

  printf("[MAIN] Global is: %d\n", global);
  ASSERT_TRUE(global == THREADCOUNT, "Race-Condition detected");
}