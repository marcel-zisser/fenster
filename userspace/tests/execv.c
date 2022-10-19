//
// Created by nico on 17.10.22.
//
//
// Created by nico on 09.10.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  char *const argv[] = {"/usr/pthreadCreate.sweb", "first", "second", "third", "1", "2", "3"};

  printf("Starting simple execv... %p\n", argv);
  execv("/usr/pthreadCreate.sweb", argv);

  printf("This should never be printed!\n");
  return 0;
}