#include "stdio.h"
#include "pthread.h"
#include "assert.h"
#include "tests/test-suite.h"

#define GROW_STANDARD_STACK "Growing the standard stack test"
#define GROW_SMALL_STACK "Growing a small stack test"

void grow_standard_stack_test();
void grow_too_small_stack_test();

int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  grow_too_small_stack_test();

  return 0;
}

char grow_stack()
{
  char array[10000];

  for(int i = 0; i < 10000; i++)
  {
    array[i] = 'a';
  }

  return array[9999];
}

void grow_too_small_stack_test()
{
  DEBUG(GROW_SMALL_STACK, "Starting testcase. (should fail)")
  pthread_t thread;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 2*4096);
  pthread_create(&thread, &attr, (void*(*)(void*))&grow_stack, NULL);

  pthread_join(thread, NULL);

  ASSERT_UNREACHABLE("Should have crashed before we get here.");
}