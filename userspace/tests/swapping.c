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

void spamPages2()
{
  char array[1000*4096];

  for(int i = 0; i < (1000*4096); i++)
  {
    array[i] = 'a';
  }

  for(int i = 0; i < (1000*4096); i += 409600/4)
  {
   printf("%c\n", array[i]);
  }
  printf("Array address: %p", array);
}

void spamPages()
{
  char array[1000*4096];

  for(int i = 0; i < (1000*4096); i++)
  {
    array[i] = 'a';
  }

  for(int i = 0; i < (1000*4096); i += (1000*4096)/4)
  {
    printf("%p %c\n", &array[i], array[i]);
  }
  printf("Array address: %p", array);
}

void swappingTest()
{
  pthread_t thread1;
  pthread_t thread2;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 1001*4096);


  pthread_create(&thread1, &attr, PTHREAD_FUNCTION_CAST(&spamPages), NULL);

  pthread_join(thread1, NULL);


}