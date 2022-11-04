#include "stdio.h"
#include "stdlib.h"
#include "wait.h"
#include "assert.h"

#define BASIC_WAITPID_TEST "Basic Waitpid Test"

int basicWaitpidTest();

int main(int argc, char **argv)
{
  basicWaitpidTest();
}

int basicWaitpidTest()
{
  int id1 = fork();
  if (id1 == -1)
  {
    printf("%s: First call to fork failed\n", BASIC_WAITPID_TEST);
    return 1;
  }
  if (id1 == 0) {
    sleep(5);
    printf("%s: Finished executing (first fork) (%zu)\n", BASIC_WAITPID_TEST, getpid());
    exit(0);
  }

  int id2 = fork();
  if (id2 == -1)
  {
    printf("%s: Second call to fork failed\n", BASIC_WAITPID_TEST);
    return 2;
  }
  if (id2 == 0) {
    sleep(1);
    printf("%s: Finished executing (second fork) (%zu)\n", BASIC_WAITPID_TEST, getpid());
    exit(0);
  }

  size_t pid1_res = waitpid(id1, NULL, NULL);
  assert(id1 == pid1_res);
  printf("Waited for %zu\n", pid1_res);

  size_t pid2_res = waitpid(id2, NULL, NULL);
  assert(id2 == pid2_res);
  printf("Waited for %zu\n", pid2_res);

  return 0;
}


