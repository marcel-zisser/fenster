//
// Created by nico on 10.10.22.
//
#include "stdio.h"
#include "pthread.h"

void basicArgTest(void* arg){
  size_t * val = (size_t *) arg;
  printf("Argument address parsed: %p\nArgument value: %lu", arg, *val);
}

int main(){
  pthread_t thread;

  size_t arg = 50;

  printf("Argument Address on Stack: %p\n", &arg);

  pthread_create(&thread, 0, (void*(*)(void*))&basicArgTest, (void*)&arg);

  printf("Returned Thread ID %ld\n", thread);
  getchar();
  return 0;
}