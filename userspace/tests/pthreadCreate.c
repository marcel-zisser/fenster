//
// Created by nico on 09.10.22.
//
#include "stdio.h"
#include "pthread.h"

#define THREADCOUNT 300
#define ROUNDS 300

int wait = 1;

void basicIPTest(){
  printf("Instruction-Pointer set correctly\n");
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

int main(){
  pthread_t threads[THREADCOUNT];

  for (int rounds = 0; rounds < ROUNDS; rounds++ ){
    for (int i = 0; i < THREADCOUNT; i++){
      pthread_create(&threads[i], 0, (void*(*)(void*))&basicRetvalTest, 0);
    }

    for (int i = 0; i < THREADCOUNT; i++){
      printf("Returned Thread ID %d\n", (int)threads[i]);
    }
  }


  return 0;
}