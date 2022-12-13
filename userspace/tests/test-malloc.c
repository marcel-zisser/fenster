//
// Created by nico on 06.12.22.
//
#include "stdio.h"
#include "stdlib.h"
#include "./tests/test-suite.h"


int main(){
  while(1){
    char* test1 = malloc(0);
    printf("%p\n", test1);
    free(test1);
    getchar();
  }

}