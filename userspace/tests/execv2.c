//
// Created by nico on 29.10.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  printf("\nPress Key to start Testcase: Execv (Testing: basic exec call with NULL argument)\n");
  getchar();

  printf("Starting simple execv...\n");
  execv("/usr/simplePrint.sweb", NULL);

  printf("This should never be printed!\n");
  return 0;
}