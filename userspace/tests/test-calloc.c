//
// Created by nico on 13.12.22.
//
#include "stdio.h"
#include "stdlib.h"
#include "./tests/test-suite.h"


int main(){
  malloc(50);
  char* ptr = malloc(50);
  size_t i = 0;

  for (i = 0; i < 50; i++){
    ptr[i] = 'A';
  }

  //printf("MAIN: %p %c %c\n", ptr,  ptr[0], ptr[i-1]);

  free(ptr);

  ptr = malloc(50);

  ASSERT_TRUE(ptr[0] == 'A' && ptr[i-1] == 'A', "MEMORY OF MALLOC FALSE")
  //printf("MAIN: %p %c %c\n", ptr,  ptr[0], ptr[i-1]);

  free(ptr);

  ptr = calloc(1, 50);

  ASSERT_TRUE(ptr[0] == 0 && ptr[i-1] == 0, "MEMORY OF CALLOC FALSE")
  //printf("MAIN: %p %c %c\n", ptr,  ptr[0], ptr[i-1]);
}