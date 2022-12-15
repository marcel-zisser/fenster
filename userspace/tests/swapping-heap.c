//
// Created by nico on 15.12.22.
//

#include "pthread.h"
#include "stdio.h"
#include "tests/test-suite.h"

void swappingHeapTest();
int spamPagesMultiThread();
void spamPages();
void swappingHeapTestMultithread();

int main()
{
  //swappingHeapTest();
  swappingHeapTestMultithread();
}

void spamPages()
{
  char* ptr = sbrk(1500*4096);

  for(int i = 0; i < 1500; i++)
  {
    char c = 'a' + (i % 26);
    ptr[i*4096] = c;
  }

  for(int i = 0; i < 1500; i++)
  {
    printf("%c", ptr[i*4096]);
  }

  printf("DONE\n");
}

void swappingHeapTest()
{
  pthread_t thread;

  pthread_create(&thread, NULL, PTHREAD_FUNCTION_CAST(&spamPages), NULL);

  pthread_join(thread, NULL);
}

int spamPagesMultiThread()
{
  char* ptr = sbrk(800*4096);

  for(int i = 0; i < 800; i++)
  {
    char c = 'a' + (i % 26);
    ptr[i*4096] = c;
  }

  for(int i = 0; i < 800; i++)
  {
    printf("%c", ptr[i*4096]);
  }

  return 0;
}

int spamPagesMultiThreadA()
{
  printf("A STARTED\n");
  char* ptr = sbrk(800*4096);

  for(int i = 0; i < 800; i++)
  {
    char c = 'a';
    ptr[i*4096] = c;
  }
  printf("WRITING DONE");
  for(int i = 0; i < 800; i++)
  {
    printf("%c", ptr[i*4096]);
  }

  return 0;
}

int spamPagesMultiThreadB()
{
  printf("B STARTED\n");
  char* ptr = sbrk(800*4096);

  for(int i = 0; i < 800; i++)
  {
    char c = 'b';
    ptr[i*4096] = c;
  }
  printf("WRITING DONE");
  for(int i = 0; i < 800; i++)
  {
    printf("%c", ptr[i*4096]);
  }

  return 0;
}

void swappingHeapTestMultithread()
{
  size_t thread_count = 2;
  pthread_t threads[thread_count];

  /*for(size_t i = 0; i < thread_count; i++)
    pthread_create(&threads[i], 0, PTHREAD_FUNCTION_CAST(&spamPagesMultiThread), NULL);*/

  pthread_create(&threads[0], 0, PTHREAD_FUNCTION_CAST(&spamPagesMultiThreadA), NULL);
  pthread_create(&threads[1], 0, PTHREAD_FUNCTION_CAST(&spamPagesMultiThreadB), NULL);

  for(size_t i = 0; i < thread_count; i++)
    pthread_join(threads[i], NULL);
}

