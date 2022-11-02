#include "stdio.h"
#include "pthread.h"
#include "assert.h"

//---------------------------------------------------------------------------------------------------------------------
#define BASIC_JOIN_TEST "Basic Join Test"
void basicJoinTest();
void* basicJoinTestThread();

//---------------------------------------------------------------------------------------------------------------------
#define MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST "Multiple Threads Join One Thread Test"
void multipleThreadsJoinOneThread();
void* joiner(void* joiner_count);
void* joinee();

#define NUMBER_OF_JOINERS 500
pthread_t joiner_ids[NUMBER_OF_JOINERS];
pthread_t joinee_id;

//---------------------------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
  basicJoinTest();
  multipleThreadsJoinOneThread();
}

//---------------------------------------------------------------------------------------------------------------------
void* basicJoinTestThread()
{
    size_t return_value = 25;
    printf("%s: Hello from the second thread, returning %zu\n", BASIC_JOIN_TEST, return_value);
    return PTHREAD_PARAMETER_CAST(return_value);
}

void basicJoinTest()
{
  pthread_t thread_id;
  int t1 = pthread_create(&thread_id, NULL, PTHREAD_FUNCTION_CAST(basicJoinTestThread), PTHREAD_PARAMETER_CAST(0));

  if(t1 != 0)
  {
    printf("%s: pthread_create failed\n", BASIC_JOIN_TEST);
    assert(t1 == 0);
  }

  void *return_value;
  t1 = pthread_join(thread_id, &return_value);

  if(t1 != 0)
  {
    printf("%s: pthread_join failed\n", BASIC_JOIN_TEST);
    assert(t1 == 0);
  }

  printf("%s: pthread_join succeeded and the return value is %ld\n", BASIC_JOIN_TEST, (size_t) return_value);
}

//---------------------------------------------------------------------------------------------------------------------
void* joinee()
{
  printf("%s: Joinee: started\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST);
  for(unsigned long long i = 0; i < 1000000000ULL; ++i); // TODO: replace with sleep
  return PTHREAD_PARAMETER_CAST(25);
}

void* joiner(void* joiner_count)
{
  printf("%s: Joiner %ld: started\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, (long)joiner_count);

  size_t default_val = 17;
  void* join_return = (void*)default_val;

  // the first joiner should join successfully, the others MUST fail
  int ret = pthread_join(joinee_id, &join_return);
  int expected_ret = (joiner_count == 0) ? 0 : -1;
  if(ret != expected_ret)
  {
    printf("%s: Joiner %ld: pthread_join %sfailed\n",
           MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, (long)joiner_count, (joiner_count == 0) ? "" : "successfully ");
    assert(ret == expected_ret);
  }

  printf("%s: Joiner %ld: recieved return value %ld (default was %zu)\n",
         MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, (long)joiner_count, (long)join_return, default_val);

  return PTHREAD_PARAMETER_CAST(join_return);
}

void multipleThreadsJoinOneThread()
{
  int ret;

  ret = pthread_create(&joinee_id, NULL, PTHREAD_FUNCTION_CAST(joinee), PTHREAD_PARAMETER_CAST(0));
  if(ret != 0)
  {
    printf("%s: pthread_create failed\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST);
    assert(ret == 0);
  }
  printf("%s: Joinee has been created with ID: %zu\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST,  joinee_id);

  for(long joiner_count = 0; joiner_count < NUMBER_OF_JOINERS; ++joiner_count) {
    ret = pthread_create(joiner_ids+joiner_count, NULL, PTHREAD_FUNCTION_CAST(joiner), PTHREAD_PARAMETER_CAST(joiner_count));
    if(ret != 0)
    {
      printf("%s: pthread_create failed\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST);
      assert(ret == 0);
    }
    printf("%s: Joiner %lu has been created with ID: %zu\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, joiner_count, joiner_ids[joiner_count]);
  }

  size_t join_return;
  for(size_t joiner_count = 0; joiner_count < NUMBER_OF_JOINERS; ++joiner_count) {
    ret = pthread_join(joiner_ids[joiner_count], PTHREAD_PARAMETER_CAST(&join_return));
    if(ret != 0)
    {
      printf("%s: pthread_join failed\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST);
      assert(ret == 0);
    }
    printf("%s: Joiner %zu with ID %zu has been joined with return: %zu\n",
           MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST, joiner_count, joiner_ids[joiner_count], join_return);
  }
}


