#include "stdio.h"
#include "pthread.h"
#include "assert.h"

//---------------------------------------------------------------------------------------------------------------------
#define BASIC_JOIN_TEST "Basic Join Test"
void basicJoin();
void* basicJoinThread();

//---------------------------------------------------------------------------------------------------------------------
#define MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST "Multiple Threads Join One Thread Test"
#define NUMBER_OF_JOINERS 5
pthread_t joiner_ids[NUMBER_OF_JOINERS];
pthread_t joinee_id;

void multipleThreadsJoinOneThread();
size_t joiner(void* joiner_count);
void* joinee();

//---------------------------------------------------------------------------------------------------------------------
#define INVALID_PARAMETERS_TEST "Invald Parameters Test"
#define KERNEL_ADDRESS 0xffffffff8011400f
#define INVALID_ID 9999999999

void invalidParameters();
void* foo(void* a);

//---------------------------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
//  basicJoin();
//  invalidParameters();
  multipleThreadsJoinOneThread();
  getchar();
}

//---------------------------------------------------------------------------------------------------------------------
void* basicJoinThread()
{
    size_t return_value = 25;
    printf("%s: Hello from the second thread, returning %zu\n", BASIC_JOIN_TEST, return_value);
    return PTHREAD_PARAMETER_CAST(return_value);
}

void basicJoin()
{
  pthread_t thread_id;
  int ret = pthread_create(&thread_id, NULL, PTHREAD_FUNCTION_CAST(basicJoinThread), PTHREAD_PARAMETER_CAST(0));

  if(ret != 0)
  {
    printf("%s: pthread_create failed\n", BASIC_JOIN_TEST);
    assert(ret == 0);
  }

  void *return_value;
  ret = pthread_join(thread_id, &return_value);

  if(ret != 0)
  {
    printf("%s: pthread_join failed\n", BASIC_JOIN_TEST);
    assert(ret == 0);
  }

  printf("%s: pthread_join succeeded and the return value is %ld\n", BASIC_JOIN_TEST, (size_t) return_value);
}

//---------------------------------------------------------------------------------------------------------------------
void* foo(void* a)
{
  printf("%zu\n", (size_t)a);
  return PTHREAD_PARAMETER_CAST(a);
}

void invalidParameters()
{
  void* valid_stack_address;
  int ret;

  // invald id
  ret = pthread_join(INVALID_ID, &valid_stack_address);
  if (ret != -1)
  {
    printf("%s: pthread_join should have failed (invalid id)\n", INVALID_PARAMETERS_TEST);
    assert(ret == -1);
  }

  pthread_t id;

  // null parameter
  ret = pthread_create(&id, NULL, PTHREAD_FUNCTION_CAST(foo), NULL);
  if (ret != 0)
  {
    printf("%s: pthread_create failed\n", INVALID_PARAMETERS_TEST);
    assert(ret == 0);
  }

  ret = pthread_join(id, NULL);
  if (ret != 0)
  {
    printf("%s: pthread_join should succeed even if value_ptr is NULL\n", INVALID_PARAMETERS_TEST);
    assert(ret == 0);
  }

  // kernel address
  ret = pthread_create(&id, NULL, PTHREAD_FUNCTION_CAST(foo), NULL);
  if (ret != 0)
  {
    printf("%s: pthread_create failed\n", INVALID_PARAMETERS_TEST);
    assert(ret == 0);
  }

  pthread_join(id, (void**)KERNEL_ADDRESS);
  if (ret != 0)
  {
    printf("%s: pthread_join should succeed even if value_ptr is a kernel address (just don't store the return)\n", INVALID_PARAMETERS_TEST);
    assert(ret == 0);
  }

}

//---------------------------------------------------------------------------------------------------------------------
void* joinee()
{
  printf("%s: Joinee: started\n", MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST);
  for(unsigned long long i = 0; i < 1000000000ULL; ++i); // TODO: replace with sleep
  return PTHREAD_PARAMETER_CAST(25);
}

size_t joiner(void* joiner_count)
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

  return default_val;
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
    for(int j = 0; j < 100; ++j); // sleep (enforce order)am
  }

  // join threads before exiting test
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


