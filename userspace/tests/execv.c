//
// Created by nico on 17.10.22.
//
//
// Created by nico on 09.10.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  char *const argv[] = {"/usr/simplePrint.sweb", "first", "second", "third", "1", "2", "3", NULL};

  printf("Starting simple execv... %p\n", argv);
  execv("/usr/simplePrint.sweb", argv);

  printf("This should never be printed!\n");
  return 0;
}