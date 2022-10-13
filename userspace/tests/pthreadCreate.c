//
// Created by nico on 09.10.22.
//
#include "stdio.h"
#include "pthread.h"

size_t basicIPTest(){
  printf("Instruction-Pointer set correctly\n");
  size_t retval = 50;
  return retval;
}

int main(){
  pthread_t thread;

  pthread_create(&thread, 0, (void*(*)(void*))&basicIPTest, 0);

  printf("Returned Thread ID %ld\n", thread);

  return 0;
}