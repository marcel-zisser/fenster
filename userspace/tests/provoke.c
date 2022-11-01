//
// Created by nico on 09.10.22.
//
#include "stdio.h"
#include "pthread.h"
#include "unistd.h"

#define THREADCOUNT 100
#define ROUNDS 1

int wait = 1;

void pthreadCreate3(){
  //printf("Instruction-Pointer set correctly\n");
  //pthread_create(&threads[i], 0, (void*(*)(void*))&pthreadCreateMultiple, 0);
  pthread_exit(0);
}

void callingExit(){
  //printf("Instruction-Pointer set correctly\n");
  while(wait == 1){

  }
  _exit(0);
}

void pthreadCreate1(){
  //printf("Instruction-Pointer set correctly\n");
  pthread_t a;
  while(wait == 1){

  }
  pthread_create(&a, 0, (void*(*)(void*))&pthreadCreate3, 0);
}





int main(){
  pthread_t threads[THREADCOUNT];

  printf("\nPress Key to start Testcase:: Pthread Create (Testing: Instruction-Pointer) (Threadcount 1)\n");
  getchar();
  for (int rounds = 0; rounds < ROUNDS; rounds++ ){
    for (int i = 0; i < THREADCOUNT; i++){
      pthread_create(&threads[i], 0, (void*(*)(void*))&pthreadCreate1, 0);
    }
    pthread_create(&threads[0], 0, (void*(*)(void*))&callingExit, 0);
  }
  printf("Press Key to create");
  getchar();
  wait = 0;

  printf("\n###########################################\n####End of main reached - press key to exit####\n###########################################\n");
  getchar();

  return 0;
}