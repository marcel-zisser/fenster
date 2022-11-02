//
// Created by nico on 29.10.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  char *const argv[] = {NULL};

  printf("\nPress Key to start Testcase: Execv (Testing: basic exec call wrong path FAIL)\n");
  getchar();

  printf("Starting simple execv... %p\n", argv);


  printf("This SHOULD be printed now!!!! retval = %d\n",  execv("HAHA USERF-FAULT", argv));
  return 0;
}