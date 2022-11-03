//
// Created by nico on 02.11.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  printf("\nPress Key to start Testcase: Execv (Testing: basic exec call with invalid address)\n");
  getchar();

  printf("Starting simple execv...\n");


  printf("This SHOULD be printed now!!!! retval = %d\n",  execv("/usr/simplePrint.sweb", (char *const*)0x8000));
  return 0;
}