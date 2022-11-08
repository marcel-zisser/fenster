#include "stdio.h"
#include "stdlib.h"
#include "unistd.h"

#define BASIC_GETPID_TEST "Basic getpid Test"

size_t basicGetpidTest();

int main(int argc, char **argv)
{
  printf("%s: The pid of the current process is %zu\n", BASIC_GETPID_TEST, basicGetpidTest());
}

size_t basicGetpidTest()
{
  size_t current_process_pid = getpid();
  return current_process_pid;
}



