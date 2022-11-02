//
// Created by nico on 29.10.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  char *const argv[] = {NULL};

  printf("\nPress Key to start Testcase: Execv (Testing: basic exec call)\n");
  getchar();

  printf("Starting simple execv... %p\n", argv);
  execv("/usr/simplePrint.sweb", argv);

  printf("This should never be printed!\n");
  return 0;
}