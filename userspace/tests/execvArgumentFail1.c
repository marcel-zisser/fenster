//
// Created by nico on 29.10.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  printf("\nPress Key to start Testcase: Execv (Testing: basic exec call with wrong arguments)\n");
  getchar();
  char *const argv[] = {"/usr/simplePrint.sweb", "first", "second", "third", "1", "2", "3"};

  printf("Starting simple execv... %p\n", argv);


  printf("This SHOULD be printed now!!!! retval = %d\n",  execv("/usr/simplePrint.sweb", argv));
  return 0;
}