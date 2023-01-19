//
// Created by marcel on 19.01.23.
//

#include "stdio.h"



int main(int argc, char **argv) {
  char *const arg[] = {NULL};

  fork();

  execv("/usr/stack-aslr-print.sweb", arg);
}