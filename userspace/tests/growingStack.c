//
// Created by marcel on 01.11.22.
//

#include "stdio.h"
#include "pthread.h"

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
  char retVal;

  pthread_attr_init(&attr);
  pthread_create(&thread, NULL, (void*(*)(void*))&fun, NULL);

  pthread_join(thread, (void*)&retVal);

  printf("RetVal of thread: %c", retVal);

  return 0;
}