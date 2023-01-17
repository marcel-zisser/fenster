//
// Created by nico on 15.12.22.
//

#include "pthread.h"
#include "stdio.h"
#include "tests/test-suite.h"
#include "wait.h"

void swappingHeapTest();
int spamPagesMultiThread();
void spamPages();
void swappingHeapTestMultithread();
void swappingHeapFork();

int main()
{
  //swappingHeapTest();
  swappingHeapTestMultithread();
  //swappingHeapFork();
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
  char* ptr = sbrk(150*4096);

  for(int i = 0; i < 150; i++)
  {
    char c = 'a' + (i % 26);
    ptr[i*4096] = c;
  }

  for(int i = 0; i < 150; i++)
  {
    printf("%c", ptr[i*4096]);
  }

  return 0;
}

int spamPagesMultiThreadReverse()
{
  char* ptr = sbrk(150*4096);

  for(int i = 0; i < 150; i++)
  {
    char c = 'a' + (i % 26);
    ptr[i*4096] = c;
  }

  for(int i = 150; i > 0; i--)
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
  size_t thread_count = 10;
  pthread_t threads[thread_count];

  for(size_t i = 0; i < thread_count; i++)
    pthread_create(&threads[i], 0, PTHREAD_FUNCTION_CAST(&spamPagesMultiThreadReverse), NULL);



  for(size_t i = 0; i < thread_count; i++)
    pthread_join(threads[i], NULL);
}

void swappingHeapFork(){
  for(int i = 0; i < 10; i++){
    printf("%d\n\n", i);
    int pid = fork();
    if(pid == 0){
      swappingHeapTestMultithread();
    } else {
      waitpid(pid,0,0);
    }
  }
}