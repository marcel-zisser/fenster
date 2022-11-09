//
// Created by nico on 09.11.22.
//
#include "stdio.h"
#include "unistd.h"
#include "pthread.h"

#define THREADCOUNT 50
int global = 0;

void threadsExecing()
{
  printf("Thread started\n");
  while(global == 0);
  printf("%d\n",execv("/usr/pthreadCreate1.sweb", NULL));

}

int main(){
  printf("\nPress Key to start Testcase: Execv (Testing: multiple threads trying to exec)\n");
  getchar();
  pthread_t threads[THREADCOUNT];
  for (int i = 0; i < THREADCOUNT; i++){
    pthread_create(&threads[i], 0, (void*(*)(void*))&threadsExecing, 0);
  }
  printf("Press Key to start Thread Race for Exec\n");
  getchar();
  global = 1;
  for (unsigned long long i = 0; i < 100000000ULL; ++i);
  printf("This should never be printed!\n");
  return 0;
}