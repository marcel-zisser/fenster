#include "stdio.h"
#include "pthread.h"
#include "./tests/test-suite.h"

#define MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST "Multiple Threads Join One Thread Test"
#define NUMBER_OF_JOINERS 5
pthread_t joiner_ids[NUMBER_OF_JOINERS];
pthread_t joinee_id = -1;

void multipleThreadsJoinOneThread();
void* joiner(void* joiner_count);
void* joinee();


int main(){
  int ret;

  ret = pthread_create(&joinee_id, NULL, PTHREAD_FUNCTION_CAST(joinee), PTHREAD_PARAMETER_CAST(0));
  ASSERT_TRUE(ret == 0, "pthread_create failed");
  ASSERT_TRUE(joinee_id, "pthread_create did not store an id");

  for(long joiner_count = 0; joiner_count < NUMBER_OF_JOINERS; ++joiner_count) {
    ret = pthread_create(joiner_ids+joiner_count, NULL, PTHREAD_FUNCTION_CAST(joiner), PTHREAD_PARAMETER_CAST(joiner_count));
    ASSERT_TRUE(ret == 0, "pthread_create failed");
    ASSERT_TRUE(joiner_ids[joiner_count], "pthread_create did not store an id");
  }

  // join threads before exiting test
  size_t join_return = 17;
  size_t count_success = 0;
  size_t count_fails = 0;
  for(size_t joiner_count = 0; joiner_count < NUMBER_OF_JOINERS; ++joiner_count) {
    ret = pthread_join(joiner_ids[joiner_count], PTHREAD_PARAMETER_CAST(&join_return));
    ASSERT_TRUE(ret == 0, "pthread_join failed");

    if (join_return == 0)
      count_success++;
    else if (join_return == -1)
      count_fails++;
  }
  ASSERT_TRUE(count_success == 1, "only one joiner should succeed at joining the joinee");
  ASSERT_TRUE(count_fails == (NUMBER_OF_JOINERS-1), "all but one thread should fail at joining the joinee");
}

void* joinee()
{
  DEBUG(MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, "Joinee started");
  sleep(5);
  DEBUG(MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, "Joiner finished");
  return PTHREAD_PARAMETER_CAST(25);
}

void* joiner(void* joiner_count)
{
  DEBUG(MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, "Joiner started");

  void* join_return = (void*)17;
  // one joiner should join successfully, the others MUST fail
  long ret = pthread_join(joinee_id, &join_return);
  void* expected_join_return = (ret == 0) ? PTHREAD_PARAMETER_CAST(25)  : PTHREAD_PARAMETER_CAST(17) ;
  ASSERT_TRUE(join_return == expected_join_return, "return value from the joined thread is incorrect");

  DEBUG(MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, "Joiner finished");

  return PTHREAD_PARAMETER_CAST(ret);
}