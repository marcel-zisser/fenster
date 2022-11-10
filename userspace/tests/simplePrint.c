//
// Created by nico on 19.10.22.
//
#include "stdio.h"
#include "assert.h"


int main(int argc, char *argv[]){
  printf("SUCCESS! %d Arguments reached new main function\n", argc);

  for (int i = 0; i < argc; i++){
    printf("%s\n", argv[i]);
  }
  return 0;
}