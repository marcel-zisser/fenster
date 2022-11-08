#include "stdio.h"
#include "stdlib.h"
#include "unistd.h"

#define GETPID_FORK_TEST "Getpid with Fork Test"

void getpidForkTest();

int main(int argc, char **argv)
{
  getpidForkTest();
}

void getpidForkTest()
{
  int pid = fork();

  if (pid == 0) {
    printf("%s: Child Process Running\n", GETPID_FORK_TEST);
    printf("The pid of the child process is %zu\n", getpid());
    exit(pid);
  }
  else if (pid > 0) {
    printf("%s: Parent Process Continuing\n", GETPID_FORK_TEST);
    printf("The pid of the parent process is %zu\n", getpid());
  }
  else {
    printf("%s: Fork failed\n", GETPID_FORK_TEST);
  }
}



