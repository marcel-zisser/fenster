//
// Created by marcel on 17.11.22.
//

#include "pthread.h"
#include "tests/test-suite.h"
#include "stdio.h"

#define ALL_THREADS_CALL_EXIT "All threads calling exit simultaneously Test"
#define THREADS_CALL_EXIT_WHILE_MORE_THREADS_ARE_CREATED "Threads call exit, while even more threads are created"

#define THREADCOUNT 100

int global = 0;

void all_threads_call_exit_test();
void thread_call_exit_while_creating_test();

int main()
{
  all_threads_call_exit_test();
  //thread_call_exit_while_creating_test();
}


void all_threads_call_exit()
{
  while(global == 0);
  exit(0);
}

void all_threads_call_exit_test()
{
  DEBUG(ALL_THREADS_CALL_EXIT, "Starting testcase.")
  global = 0;
  pthread_t threads[THREADCOUNT];

  for(size_t i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threads[i], NULL, PTHREAD_FUNCTION_CAST(&all_threads_call_exit), NULL);
  }
  sleep(2);
  global = 1;
}

void thread_call_exit_while_creating()
{
  exit(0);
}

void thread_call_exit_while_creating_test()
{
  DEBUG(THREADS_CALL_EXIT_WHILE_MORE_THREADS_ARE_CREATED, "Starting testcase.")

  pthread_t threads[THREADCOUNT];

  for(size_t i = 0; i < THREADCOUNT; i++)
  {
    pthread_create(&threads[i], NULL, PTHREAD_FUNCTION_CAST(&all_threads_call_exit), NULL);
  }
  ASSERT_UNREACHABLE("Exit should have been called before creates were finished.")
}