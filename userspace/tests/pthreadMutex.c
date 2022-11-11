//
// Created by nico on 10.11.22.
//
#include <stdio.h>
#include "pthread.h"
#include "assert.h"
#include "test-suite.h"

#define THREADCOUNT 100

int global = 0;
pthread_mutex_t lock;

void increaseGlobal()
{
  pthread_mutex_lock(&lock);
  global = global + 1;
  printf("Increased global to: %d\n", global);
  pthread_mutex_unlock(&lock);
}

int main()
{
  pthread_t threadList[THREADCOUNT];

  pthread_mutex_init(&lock, NULL);
  pthread_mutex_lock(&lock);
  pthread_create(&threadList[0], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  getchar();
  pthread_create(&threadList[1], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  getchar();
  pthread_create(&threadList[2], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  getchar();
  /*for(int i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
  }


  pthread_mutex_destroy(&lock);

  printf("[MAIN] Global is: %d\n", global);
  ASSERT_TRUE(global == 100, "Race-Condition detected");*/
}