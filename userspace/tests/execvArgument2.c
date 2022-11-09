//
// Created by nico on 09.11.22.
//
#include "stdio.h"
#include "unistd.h"

int main(){

  printf("\nPress Key to start Testcase: Execv (Testing: basic exec call with arguments)\n");
  getchar();
  char *const argv[] = {"first", "first", 0};

  printf("Starting simple execv... %p\n", argv);
  size_t pid = fork();
  if (pid == 0) {
    printf("Calling Exec\n");
    execv("/usr/simplePrint.sweb", argv);
  }

  printf("This should be printed by the parent process\n");
  return 0;
}