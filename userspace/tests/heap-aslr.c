//
// Created by nico on 19.01.23.
//

#include "stdio.h"



int main(int argc, char **argv) {
  char *const arg[] = {NULL};

  fork();

  execv("/usr/heap-aslr-print.sweb", arg);
}