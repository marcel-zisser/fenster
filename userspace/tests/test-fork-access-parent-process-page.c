#include "stdio.h"
#include "stdlib.h"
#include "assert.h"
#include "pthread.h"
#include "./tests/test-suite.h"

#define FORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS "Fork and access parent process page"

size_t* global_pointer;
pthread_mutex_t lock;


void writeOnStack(){
  size_t var = 45;
  global_pointer = &var;

  pthread_mutex_lock(&lock);
  DEBUG(FORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS, "Thread Dying\n");
}

int main(){
  DEBUG(FORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS, "Starting Test\n");
  pthread_t t1;

  pthread_mutex_init(&lock, NULL);
  pthread_mutex_lock(&lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&writeOnStack, NULL);

  for ( int i = 0; i < 1000000000; i++ ){}

  pthread_mutex_unlock(&lock);
  size_t pid = fork();

  for ( int i = 0; i < 1000000000; i++ ){}


  if (pid == 0){
    ASSERT_TRUE(*global_pointer == 45, "ACCESS TO PARENT PAGE FAILED");
    printf("ACCESS TO PARENT PAGE: %lu", *global_pointer);
  }
}