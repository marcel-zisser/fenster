//
// Created by marcel on 02.11.22.
//

#include "stdio.h"
#include "pthread.h"
#include "assert.h"
#include "tests/test-suite.h"

#define SELECT_STACK_ADDRESS "Select specific stack address test"
#define SELECT_INVALID_STACK_ADDRESS "Select invalid stack address test"

void select_stack_address_test();
void select_invalid_stack_address_test();

int main()
{
  select_stack_address_test();
  select_invalid_stack_address_test();
  return 1;
}

void select_stack_address()
{
  int a = 0;
  ASSERT_TRUE(&a < (int*)0x0000800000000000 && &a >= (int*)0x0000799999999000, "Variable is not in correct memory region.");
}

void select_stack_address_test()
{
  DEBUG(SELECT_STACK_ADDRESS, "Starting testcase.")

  pthread_t thread;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstackaddr(&attr, (void*)0x0000799999999999);

  pthread_create(&thread, &attr, PTHREAD_FUNCTION_CAST(&select_stack_address), NULL);

  pthread_join(thread, NULL);
}

void select_invalid_stack_address()
{
  ASSERT_UNREACHABLE("Should never get here.");
}

void select_invalid_stack_address_test()
{
  DEBUG(SELECT_INVALID_STACK_ADDRESS, "Starting testcase.")

  pthread_t thread;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstackaddr(&attr, (void*)KERNEL_ADDRESS);

  int retVal = pthread_create(&thread, &attr, PTHREAD_FUNCTION_CAST(&select_invalid_stack_address), NULL);

  ASSERT_TRUE(retVal == -1, "Created thread with invalid stack address attribute.")
}