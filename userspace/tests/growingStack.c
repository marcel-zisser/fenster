//
// Created by marcel on 01.11.22.
//

#include "stdio.h"
#include "pthread.h"
#include "assert.h"

char fun()
{
  char array[10000];

  for(int i = 0; i < 10000; i++)
  {
    array[i] = 'a';
  }

  return array[9999];
}

int main()
{
  pthread_t thread;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_create(&thread, NULL, (void*(*)(void*))&fun, NULL);

  pthread_join(thread, NULL);

  assert(1 && "If we get here everything worked");

  return 0;
}