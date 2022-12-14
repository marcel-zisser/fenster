//
// Created by nico on 06.12.22.
//
#include "stdio.h"
#include "stdlib.h"
#include "./tests/test-suite.h"


int main(){
  while(1){
    char* test1 = malloc(4096);
    char* test2 = malloc(4096);
    printf("%p\n", test1);
    free(test2);
    getchar();
  }

}