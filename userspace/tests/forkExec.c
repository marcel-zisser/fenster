//
// Created by nico on 01.11.22.
//
#include "stdio.h"
#include "stdlib.h"
#include "assert.h"

#define BASIC_FORK_TEST "Basic Fork & Exec Test"

void basicForkTest();

int main(int argc, char **argv)
{
  basicForkTest();
}

void basicForkTest()
{
  char *const argv[] = {NULL};
  int id = fork();
  if (id == 0) {
    printf("%s: Child Process Running\n", BASIC_FORK_TEST);
    execv("/usr/simplePrint.sweb", argv);
    exit(id);
  }
  else if (id > 0) {
    printf("%s: Parent Process Continuing\n", BASIC_FORK_TEST);
  }
  else {
    printf("%s: Fork failed\n", BASIC_FORK_TEST);
  }
}