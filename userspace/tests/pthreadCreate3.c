//
// Created by nico on 29.10.22.
//
#include "stdio.h"
#include "pthread.h"
#define THREADCOUNT 200
#define ROUNDS 1

int wait = 1;

void basicIPTest(){
  printf("Instruction-Pointer set correctly\n");
  pthread_exit(0);
}

size_t basicRetvalTest(){
  size_t retval = 50;
  return retval;
}

void busyWaitOnThreads(){
  while(wait){

  }
  printf("Returning\n");
}

void basicArgTest(void* arg){
  size_t * val = (size_t *) arg;
  printf("Argument address parsed: %p\nArgument value: %lu", arg, *val);
}

int main(){
  pthread_t threads[THREADCOUNT];
  size_t args[THREADCOUNT];

  printf("\nPress Key to start Testcase: Pthread Create (Testing: Instruction-Pointer) (Threadcount 200)\n");
  getchar();
  for (int rounds = 0; rounds < ROUNDS; rounds++ ){
    for (int i = 0; i < THREADCOUNT; i++){
      pthread_create(&threads[i], 0, (void*(*)(void*))&basicIPTest, 0);
    }

    for (int i = 0; i < THREADCOUNT; i++){
      printf("Returned Thread ID %d\n", (int)threads[i]);
    }
  }

  printf("\nPress Key to start Testcase: Pthread Create (Testing: Retval) (Threadcount 200)\n");
  getchar();
  for (int rounds = 0; rounds < ROUNDS; rounds++ ){
    for (int i = 0; i < THREADCOUNT; i++){
      pthread_create(&threads[i], 0, (void*(*)(void*))&basicRetvalTest, 0);
    }

    for (int i = 0; i < THREADCOUNT; i++){
      printf("Returned Thread ID %d\n", (int)threads[i]);
    }
  }

  printf("\nPress Key to start Testcase: Pthread Create (Testing: Argument) (Threadcount 200)\n");
  getchar();
  for (size_t rounds = 0; rounds < ROUNDS; rounds++ ){

    for (int i = 0; i < THREADCOUNT; i++){
      args[i] = i;
      pthread_create(&threads[i], 0, (void*(*)(void*))&basicArgTest, (void*)&args[i]);
    }

    for (int i = 0; i < THREADCOUNT; i++){
      printf("Returned Thread ID %d\n", (int)threads[i]);
    }
  }

  printf("\n###########################################\n####End of main reached - press to exit####\n###########################################\n");
  getchar();

  return 0;
}