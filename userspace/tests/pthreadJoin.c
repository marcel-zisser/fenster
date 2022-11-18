#include "stdio.h"
#include "pthread.h"
#include "./tests/test-suite.h"

//---------------------------------------------------------------------------------------------------------------------
#define BASIC_JOIN_TEST "Basic Join Test"
void basicJoin();
void* basicJoinThread();

//---------------------------------------------------------------------------------------------------------------------
#define MULTIPLE_THREADS_JOIN_ONE_THREAD_TEST "Multiple Threads Join One Thread Test"
#define NUMBER_OF_JOINERS 5
pthread_t joiner_ids[NUMBER_OF_JOINERS];
pthread_t joinee_id = -1;

void multipleThreadsJoinOneThread();
void* joiner(void* joiner_count);
void* joinee();

//---------------------------------------------------------------------------------------------------------------------
#define INVALID_PARAMETERS_TEST "Invald Parameters Test"
#define INVALID_ID 9999999999

void invalidParameters();
void* foo(void* a);

//---------------------------------------------------------------------------------------------------------------------
#define SELF_JOIN_TEST "Thread joins itself Test"
pthread_t thread;

void selfJoin();

//---------------------------------------------------------------------------------------------------------------------
#define DETACHED_THREAD_JOIN_TEST "Thread joins itself Test"

void joinDetachedThread();

//---------------------------------------------------------------------------------------------------------------------
#define JOIN_IN_LOOP_TEST "Join called in a loop Test"
#define NUMBER_OF_THREADS 3

pthread_t joiner_threads[NUMBER_OF_THREADS];

void loopedJoin();

//---------------------------------------------------------------------------------------------------------------------
int main(int argc, char **argv) {

// NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
//  basicJoin();
//  invalidParameters();
//  multipleThreadsJoinOneThread();
//  selfJoin();
//  joinDetachedThread();
  loopedJoin();

}

//---------------------------------------------------------------------------------------------------------------------
void* basicJoinThread()
{
    DEBUG(BASIC_JOIN_TEST, "Hello from the second thread");
    return PTHREAD_PARAMETER_CAST(25);
}

void basicJoin()
{
  pthread_t id = 0;
  int ret = pthread_create(&id, NULL, PTHREAD_FUNCTION_CAST(basicJoinThread), PTHREAD_PARAMETER_CAST(0));
  ASSERT_TRUE(ret == 0, "pthread_create failed");
  ASSERT_TRUE(id, "pthread_create did not store an id")

  void *return_value;
  ret = pthread_join(id, &return_value);
  ASSERT_TRUE(ret == 0, "pthread_join failed");
  ASSERT_TRUE(return_value == (void*)25, "pthread_join returned incorrect return from joinee");
}

//---------------------------------------------------------------------------------------------------------------------
void* foo(void* a)
{
  printf("%zu\n", (size_t)a);
  return PTHREAD_PARAMETER_CAST(a);
}

void invalidParameters() {
  void *valid_stack_address;
  int ret;

  // invald id
  ret = pthread_join(INVALID_ID, &valid_stack_address);
  ASSERT_TRUE(ret == -1, "pthread_join should fail due to an invalid id");

  // null parameter
  {
    pthread_t id = 0;
    ret = pthread_create(&id, NULL, PTHREAD_FUNCTION_CAST(foo), NULL);
    ASSERT_TRUE(ret == 0, "pthread_create failed");
    ASSERT_TRUE(id, "pthread_create did not store an id");

    ret = pthread_join(id, NULL);
    ASSERT_TRUE(ret == 0, "pthread_join should succeed even if value_ptr is NULL");
  }

  // kernel address
  {
    pthread_t id = 0;
    ret = pthread_create(&id, NULL, PTHREAD_FUNCTION_CAST(foo), NULL);
    ASSERT_TRUE(ret == 0, "pthread_create failed");
    ASSERT_TRUE(id, "pthread_create did not store an id");

    ret = pthread_join(id, (void **) KERNEL_ADDRESS);
    ASSERT_TRUE(ret == -1, "pthread_join should fail if value_ptr is a kernel address");
  }
}

//---------------------------------------------------------------------------------------------------------------------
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

void multipleThreadsJoinOneThread()
{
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

//---------------------------------------------------------------------------------------------------------------------

void* simpleRoutine()
{
  DEBUG(SELF_JOIN_TEST, "Hello from the thread!");
  sleep(2);
  DEBUG(SELF_JOIN_TEST, "Finished sleeping!");

  int ret = pthread_join(thread, NULL);
  ASSERT_TRUE(ret == -1, "pthread_join should have failed since thread is trying to join itself");

  return 0;
}

void selfJoin()
{
  int ret = pthread_create(&thread, NULL, PTHREAD_FUNCTION_CAST(simpleRoutine), PTHREAD_PARAMETER_CAST(0));
  ASSERT_TRUE(ret == 0, "pthread_create failed");
}

//---------------------------------------------------------------------------------------------------------------------

void* detachThread()
{
  DEBUG(DETACHED_THREAD_JOIN_TEST, "Hello from the thread that is about to get detached");
  sleep(2);
  pthread_detach(thread);
  DEBUG(DETACHED_THREAD_JOIN_TEST, "Thread got detached, now exiting");
  return 0;
}

void joinDetachedThread()
{
  int ret = pthread_create(&thread, NULL, PTHREAD_FUNCTION_CAST(detachThread), PTHREAD_PARAMETER_CAST(0));
  ASSERT_TRUE(ret == 0, "pthread_create failed");

  ret = pthread_join(thread, NULL);
  ASSERT_TRUE(ret == -1, "preventing to join detached thread failed");
}

//---------------------------------------------------------------------------------------------------------------------

void* loopedSleep(int index)
{
  int ret;

  DEBUG(JOIN_IN_LOOP_TEST, "Thread enters the method");
  sleep(5);
  DEBUG(JOIN_IN_LOOP_TEST, "Thread finished with sleeping, will join now");

  ret = pthread_join(joiner_threads[index], NULL);
  printf("The return value of the join is: %d\n", ret);

  return 0;
}

void loopedJoin()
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

