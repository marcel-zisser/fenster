//
// Created by marcel on 02.11.22.
//

#include "stdio.h"
#include "pthread.h"
#include "assert.h"


void fun()
{
  int a = 0;
  printf("Address of Stack variable: %p", &a);
}

int main()
{
  pthread_t thread;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstackaddr(&attr, (void*)0x700000000000);

  pthread_create(&thread, &attr, (void*(*)(void*))&fun, NULL);

  pthread_join(thread, NULL);

  return 1;
}