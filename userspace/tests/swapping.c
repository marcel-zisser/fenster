//
// Created by marcel on 04.12.22.
//

#include "pthread.h"
#include "stdio.h"
#include "tests/test-suite.h"

void swappingTest();

int main()
{
  swappingTest();
}

void spamPages()
{
  char array[999*4096];

  for(int i = 0; i < (998*4096); i += 100)
  {
    array[i] = 'a';
  }

  for(int i = 0; i < (998*4096); i += 100)
  {
   printf("%c", array[i]);
  }
  printf("Array address: %p", array);
  getchar();
}

void swappingTest()
{
  pthread_t threads;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 1000*4096);


  pthread_create(&threads, &attr, PTHREAD_FUNCTION_CAST(&spamPages), NULL);

  pthread_join(threads, NULL);

}