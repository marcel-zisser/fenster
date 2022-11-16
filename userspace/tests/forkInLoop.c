#include "stdio.h"
#include "stdlib.h"
#include "assert.h"

#define FORK_IN_LOOP "Fork in a Loop"
#define PROCESS_COUNT 10000

int forkInLoop();

int main(int argc, char **argv)
{
  forkInLoop();
}

int forkInLoop()
{
  int parent_process_counter = 0;

  for (int counter = 0; counter < PROCESS_COUNT; counter++)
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

  assert(parent_process_counter == PROCESS_COUNT);

  return 0;
}