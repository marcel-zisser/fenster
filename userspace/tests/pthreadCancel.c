//
// Created by marcel on 14.10.22.
//

#include "pthread.h"
#include "stdio.h"
#include "assert.h"
#include "./tests/test-suite.h"

#define CANCEL_SYNC "Basic synchronous cancel Test"
#define CANCEL_ASYNC "Basic asynchronous cancel Test"
#define CANCEL_DISABLED "Disable cancellation Test"

void testcase_cancel_sync();
void testcase_cancel_async();
void testcase_cancel_disabled();

pthread_spinlock_t lock;

int main()
{
  pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE);
  testcase_cancel_sync();
  testcase_cancel_async();
  testcase_cancel_disabled();
  pthread_spin_destroy(&lock);
}

void cancel_sync()
{
  pthread_spin_lock(&lock);
  pthread_spin_unlock(&lock);
  printf("This is a test! This should not be printed");
  ASSERT_UNREACHABLE("Thread should have been canceled at Syscall!")
}

void testcase_cancel_sync()
{
  DEBUG(CANCEL_SYNC, "Starting Testcase\n");

  pthread_t thread;
  void* retVal;

  pthread_spin_lock(&lock);
  pthread_create(&thread, NULL, (void*(*)(void*))&cancel_sync, NULL);
  pthread_cancel(thread);
  pthread_spin_unlock(&lock);

  pthread_join(thread, &retVal);
  ASSERT_TRUE(retVal == PTHREAD_CANCELED, "RetVal of canceled thread should be PTHREAD_CANCELED");
}

void cancel_async()
{
  int value = 0;
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);

  while(1)
  {
    value++;
  }
}

void testcase_cancel_async()
{
  DEBUG(CANCEL_ASYNC, "Starting Testcase\n");

  pthread_t thread;
  void* retVal;

  pthread_create(&thread, NULL, (void*(*)(void*))&cancel_async, NULL);
  pthread_cancel(thread);

  pthread_join(thread, &retVal);
  ASSERT_TRUE(retVal == PTHREAD_CANCELED, "RetVal of canceled thread should be PTHREAD_CANCELED");
}

int cancel_disabled()
{
  int old_state;

  pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old_state);
  printf("This should be printed, since cancel is disabled\n");
  ASSERT_TRUE(old_state == PTHREAD_CANCEL_ENABLE, "Old state of cancel state should be enabled by default.");

  return 0;
}

void testcase_cancel_disabled()
{
  DEBUG(CANCEL_DISABLED, "Starting Testcase\n");

  pthread_t thread;
  void* retVal;

  pthread_create(&thread, NULL, (void*(*)(void*))&cancel_disabled, NULL);
  sleep(1);
  pthread_cancel(thread);

  pthread_join(thread, &retVal);
  ASSERT_TRUE(retVal != PTHREAD_CANCELED, "RetVal of canceled thread should not be PTHREAD_CANCELED");
}