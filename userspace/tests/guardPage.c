//
// Created by nico on 17.11.22.
//

#include "stdio.h"
#include "pthread.h"
#include "assert.h"
#include "./tests/test-suite.h"

size_t* global;

void fun()
{
  printf("Starting Address: %p\n", global);
  for (size_t i = 0; i < 512; i++){
    global++;
  }
  printf("End Address: %p\n", global);
  printf("%lu\n", *global);
  ASSERT_UNREACHABLE("SHOULD NOT BE REACHED AFTER STACKPAGE")
}

int main()
{
  pthread_t thread;
  pthread_attr_t attr;

  size_t var = 0;
  global = &var;

  pthread_attr_init(&attr);
  attr.stacksize = 4096;
  pthread_create(&thread, &attr, (void*(*)(void*))&fun, NULL);

  pthread_join(thread, NULL);

  return 0;
}