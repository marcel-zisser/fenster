#include "stdio.h"
#include "stdlib.h"
#include "assert.h"
#include "./tests/test-suite.h"

#define FORK_IN_LOOP "Fork in Loop Test"


int main(){
  int parent_process_counter = 0;
  int loop_limit = 10;

  DEBUG(FORK_IN_LOOP, "Starting Testcase\n");

  for (int counter = 0; counter < loop_limit; counter++)
  {
    int id = fork();
    if(id == 0)
    {
      printf("Hello, I am the child %d process, my id is: %d\n", counter, id);
      exit(0);
    }
    else
    {
      parent_process_counter++;
      printf("Hello, I am the parent process %d and my id is: %d\n", counter, id);
    }
  }
  printf("END OF TESTCASE\n");
  ASSERT_TRUE(parent_process_counter == loop_limit, "Wrong forked process count");

}