#include "unistd.h"
#include "stdio.h"
#include "pthread.h"
#include "wait.h"
#include "tests/test-suite.h"

#define MULTI_THREAD_COW_TEST "Multi-Threading cow test"

int global = 0;
pthread_mutex_t lock;

void multi_threaded_cow_test();

int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  multi_threaded_cow_test();
}

void multi_threaded_cow(int i)
{
  pthread_mutex_lock(&lock);

  printf("[%d] Child value: %d\n", i, global);

  printf("To update global press any button. (Please check mem usage)\n");
  getchar();
  global = i + 1;
  printf("To continue press any button. (Please check mem usage)\n");
  getchar();

  pthread_mutex_unlock(&lock);
}

void multi_threaded_cow_test()
{
  DEBUG(MULTI_THREAD_COW_TEST, "Starting testcase")

  int pid = fork();

  if(pid == 0) //child
  {
    pthread_t threads[5];
    pthread_mutex_init(&lock, NULL);
    for(size_t i = 0; i < 5; i++)
    {
      pthread_create(&threads[i], NULL, PTHREAD_FUNCTION_CAST(&multi_threaded_cow), PTHREAD_PARAMETER_CAST(i));
    }

    for(size_t i = 0; i < 5; i++)
    {
      pthread_join(threads[i], NULL);
    }
    ASSERT_TRUE(global != 0, "Global should have changed")
    pthread_mutex_destroy(&lock);
    exit(0);
  }
  else //parent
  {
    waitpid(pid, NULL, NULL);
    printf("Parent value: %d\n", global);
    ASSERT_TRUE(global == 0, "Global should not have changed")
  }
}