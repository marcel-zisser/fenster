#include "stdio.h"
#include "stdlib.h"
#include "unistd.h"
#include "./tests/test-suite.h"

#define BASIC_GETPID_TEST "Basic getpid Test"
#define GETPID_FORK_TEST "Getpid with Fork Test"

void basicGetpidTest();
void getpidForkTest();

int main(int argc, char **argv) {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  // basicGetpidTest();
  getpidForkTest();
}

void basicGetpidTest()
{
  size_t current_process_pid = getpid();
  printf("%s: The pid of the current process is %zu\n", BASIC_GETPID_TEST, current_process_pid);
}

void getpidForkTest()
{
  int pid = fork();

  if (pid == 0) {
    DEBUG(GETPID_FORK_TEST, "Child Process Running");
    printf("The pid of the child process is %zu\n", getpid());
    exit(pid);
  }
  else if (pid > 0) {
    DEBUG(GETPID_FORK_TEST, "Parent Process Continuing");
    printf("The pid of the parent process is %zu\n", getpid());
  }
  else {
    DEBUG(GETPID_FORK_TEST, "Fork failed");
  }
}



