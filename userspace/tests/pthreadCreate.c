//
// Created by nico on 09.10.22.
//
#include "stdio.h"
#include "pthread.h"

void basicIPTest(){
  printf("Instruction-Pointer set correctly\n");
}

int main(){
  pthread_t thread;

  pthread_create(&thread, 0, (void*(*)(void*))&basicIPTest, 0);

  printf("Returned Thread ID %ld\n", thread);

  return 0;
}