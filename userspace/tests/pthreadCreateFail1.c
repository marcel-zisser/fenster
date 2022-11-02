//
// Created by nico on 29.10.22.
//
#include "stdio.h"
#include "pthread.h"


void basicIPTest(){
  printf("Instruction-Pointer set correctly\n");
  pthread_exit(0);
}

int main(){
  pthread_t thread;
  int addr = 1;

  printf("\nPress Key to start Testcase:: Pthread Create (Testing: Instruction-Pointer FAIL) (Threadcount 1)\n");
  getchar();
  printf("Setting IP TO: %p\n", &addr );
  pthread_create(&thread, 0, (void*(*)(void*))&addr, 0);
  printf("\n###########################################\n####End of main reached - press key to exit####\n###########################################\n");
  getchar();

  return 0;
}