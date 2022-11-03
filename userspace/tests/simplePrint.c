//
// Created by nico on 19.10.22.
//
#include "stdio.h"
#include "assert.h"


int main(int argc, char *argv[]){
  printf("%p %d Arguments reached new main function - press key to exit\n",argv, argc);
  //assert(argv[1][0] && "TEST");
  for (int i = 0; i < argc; i++){
    printf("%s\n", argv[i]);
  }
  return 0;
}