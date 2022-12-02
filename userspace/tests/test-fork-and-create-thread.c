#include "stdio.h"
#include "stdlib.h"
#include "assert.h"
#include "sched.h"
#include "pthread.h"
#include "wait.h"
#include "./tests/test-suite.h"

#define CREATE_THREAD_AFTER_FORK "Create a thread after forking"

void simple_function()
{
  printf("TEST\n");
}

int main(){  
  DEBUG(CREATE_THREAD_AFTER_FORK, "Starting Testcase");
  pthread_t thread;

  int pid = fork();

  if(pid == 0)
  {
    pthread_create(&thread, NULL, PTHREAD_FUNCTION_CAST(&simple_function), NULL);
    sched_yield();
    sleep(1);
    pthread_join(thread, NULL);
  } else
  {
    waitpid(pid, NULL, NULL);
  }
  pthread_exit(0);
}