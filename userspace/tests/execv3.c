//
// Created by nico on 29.10.22.
//
#include "stdio.h"
#include "unistd.h"
#include "pthread.h"

void threadPrint()
{
  printf("Thread started\n");
  while(1) {
    for (unsigned long long i = 0; i < 100000000ULL; ++i); // replace with sleep later
    printf("Thread printing\n");
  }

}

int main(){

  printf("\nPress Key to start Testcase: Execv (Testing: exec killing running threads)\n");
  getchar();
  pthread_t threads[5];
  pthread_create(&threads[0], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[1], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[2], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[3], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[4], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  printf("Threads are now running - press key to call execv\n");
  getchar();
  execv("/usr/pthreadCreate1.sweb", NULL);
  printf("This should never be printed!\n");
  return 0;
}