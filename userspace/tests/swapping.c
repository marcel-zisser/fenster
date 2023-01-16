//
// Created by marcel on 04.12.22.
//

#include "pthread.h"
#include "stdio.h"
#include "tests/test-suite.h"
#include "wait.h"

void swappingTest();
void swappingTestRecursive();
void swappingTestMultithread();
void swappingFork();

int main()
{
//   swappingTest();
//  swappingTestRecursive();
  //for (int i = 0; i < 10; i++){
    //swappingTestMultithread();
  //}

  swappingFork();
}

void spamPages()
{
  char array[999*4096];

  for(int i = 0; i < (998*4095); i += 2601)
  {
    char c = 'a' + (i % 26);
    array[i] = c;
  }

  for(int i = 0; i < (998*4095); i += 2601)
  {
   printf("%c", array[i]);
  }
  printf("\nArray address: %p", array);
  getchar();
}

void swappingTest()
{
  pthread_t thread;
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 1000*4096);


  pthread_create(&thread, &attr, PTHREAD_FUNCTION_CAST(&spamPages), NULL);

  pthread_join(thread, NULL);

}

void swappingTestRecursiveTest(int depth)
{
  char array[4096];

  array[100] = (char)('a' + (depth % 26));
  printf("%c", array[100]);

  if(depth < 1050)
  {
    swappingTestRecursiveTest(depth + 1);
  }

  printf("%c", array[100]);

  return;

}

void swappingTestRecursive()
{
  pthread_t thread;
  pthread_attr_t attr;
  size_t depth= 0;

  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 1100*4096);

  pthread_create(&thread, &attr, PTHREAD_FUNCTION_CAST(&swappingTestRecursiveTest), PTHREAD_PARAMETER_CAST(depth));

  pthread_join(thread, NULL);

}

void spamPagesMultiThread()
{
  char array[199*4096];

  for(int i = 0; i < (199*4095); i += 2601)
  {
    char c = 'a' + (i % 26);
    array[i] = c;
  }

  for(int i = 0; i < (199*4095); i += 2601)
  {
    printf("%c", array[i]);
  }
}

void swappingTestMultithread()
{
  size_t thread_count = 10;
  pthread_t threads[thread_count];
  pthread_attr_t attr;

  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 200*4096);

  for(size_t i = 0; i < thread_count; i++)
    pthread_create(&threads[i], &attr, PTHREAD_FUNCTION_CAST(&spamPagesMultiThread), NULL);

  for(size_t i = 0; i < thread_count; i++)
    pthread_join(threads[i], NULL);
}

void swappingFork(){
  for(int i = 0; i < 10; i++){
    printf("%d\n\n", i);
    int pid = fork();
    if(pid == 0){
      swappingTestMultithread();
    } else {
      waitpid(pid,0,0);
    }
  }
}