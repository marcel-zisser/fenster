//
// Created by nico on 17.10.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  printf("\nPress Key to start Testcase: Execv (Testing: basic exec call with arguments)\n");
  getchar();
  char *const argv[] = {"/usr/simplePrint.sweb", "first", "second", "third", "1", "2", "3", NULL};

  printf("Starting simple execv... %p\n", argv);
  execv("/usr/simplePrint.sweb", argv);

  printf("This should never be printed!\n");
  return 0;
}