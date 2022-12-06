#include "stdio.h"
#include "pthread.h"
#include "sched.h"
#include "./tests/test-suite.h"

#define JOIN_IN_LOOP_TEST "Join called in a loop Test"
#define NUMBER_OF_THREADS 3

pthread_t joiner_threads[NUMBER_OF_THREADS];

void* loopedSleep(int index)
{
  int ret;

  DEBUG(JOIN_IN_LOOP_TEST, "Thread enters the method");
  for (size_t i = 0; i < 5; i++)
  {
    sched_yield();
  }
  
  sleep(1);
  DEBUG(JOIN_IN_LOOP_TEST, "Thread finished with sleeping, will join now");

  ret = pthread_join(joiner_threads[index], NULL);
  printf("The return value of the join is: %d\n", ret);

  return 0;
}

int main()
{
  int ret;

  DEBUG(JOIN_IN_LOOP_TEST, "Creating threads");
  for (long i = 0; i < 3; i++)
  {
    ret = pthread_create(joiner_threads + i, NULL, PTHREAD_FUNCTION_CAST(loopedSleep), PTHREAD_PARAMETER_CAST((i + 1)%3));
    ASSERT_TRUE(ret == 0, "pthread_create failed");
  }
  pthread_exit(0);
}