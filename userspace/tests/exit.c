#include "pthread.h"
#include "tests/test-suite.h"
#include "stdio.h"

#define ALL_THREADS_CALL_EXIT "All threads calling exit simultaneously Test"
#define THREADS_CALL_EXIT_WHILE_MORE_THREADS_ARE_CREATED "Threads call exit, while even more threads are created"
#define FORK_EXIT_PARENT "Fork & Exit the parent Test"
#define JOIN_ON_EXITING_THREAD "Join on exiting thread test"

#define THREADCOUNT 100

int global = 0;

void all_threads_call_exit_test();
void thread_call_exit_while_creating_test();
void fork_exit_parent();
void join_on_exiting_thread();
void threadExiting();

int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  // EXIT is also tested in a lot of other testcases e.g. mutexes
  // all_threads_call_exit_test();
  // thread_call_exit_while_creating_test();
  // fork_exit_parent();
  join_on_exiting_thread();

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

void fork_exit_parent(){
  DEBUG(FORK_EXIT_PARENT, "Starting testcase.\n")
  size_t pid = fork();

  if (pid != 0){
    DEBUG(FORK_EXIT_PARENT, "Parent Exiting.\n")
    exit(0);
  }

  sleep(1);

  DEBUG(FORK_EXIT_PARENT, "Child Printing.\n")
}

void join_on_exiting_thread(){
  DEBUG(JOIN_ON_EXITING_THREAD, "Starting testcase.")

  pthread_t threads[1];

  void** retval = 0;

  for(size_t i = 0; i < 1; i++)
  {
    pthread_create(&threads[i], NULL, PTHREAD_FUNCTION_CAST(&threadExiting), NULL);
  }

  pthread_join(threads[0], retval);

}

void threadExiting(){
  sleep(1);
  exit(0);
}