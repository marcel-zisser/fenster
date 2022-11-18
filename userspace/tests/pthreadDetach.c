#include "stdio.h"
#include "pthread.h"
#include "assert.h"
#include "tests/test-suite.h"

#define BASIC_DETACH "Basic detach Test"
#define DETACH_WHILE_JOINS_WAITS "Detach while join is already waiting Test"

void basic_detach_test();
void detach_while_join_is_waiting_test();

int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  // basic_detach_test();
  detach_while_join_is_waiting_test();
}

void basic_detach()
{
  sleep(1);
}

void basic_detach_test()
{
  DEBUG(BASIC_DETACH, "Testcase starting.")

  pthread_t thread;

  pthread_create(&thread, NULL, PTHREAD_FUNCTION_CAST(&basic_detach), NULL);
  pthread_detach(thread);

  ASSERT_TRUE(pthread_join(thread, NULL) == -1, "Did not return -1, even though thread was detached.")
}

void detach_while_join_is_waiting(pthread_t* thread)
{
  sleep(1);
  pthread_detach(*thread);
}

void detach_while_join_is_waiting_test()
{
  DEBUG(DETACH_WHILE_JOINS_WAITS, "Testcase starting.")

  pthread_t thread;

  pthread_create(&thread, NULL, PTHREAD_FUNCTION_CAST(&basic_detach), PTHREAD_PARAMETER_CAST(&thread));
  pthread_join(thread, NULL);

  ASSERT_TRUE(pthread_join(thread, NULL) == -1, "Did not return -1, even though thread was detached.")
}