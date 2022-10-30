#include "stdio.h"
#include "stdlib.h"
#include "assert.h"

#define FORK_TWICE "Fork Twice Test"

void forkTwiceTest();

int main(int argc, char **argv)
{
  forkTwiceTest();
}

void forkTwiceTest()
{
  int id1 = fork(); // at this point we have parent and child1 = 2 processes
  int id2 = fork(); // at this point we have parent, child1, child2 and child of child1 = 4 processes

  if (id1 == 0) {  // we are either child1 or child of child1

    if (id2 == 0)  // we are a child of child1 (created with the second fork call)
      printf("%s: Grandchild Process Running\n", FORK_TWICE);
    else           // first child of the parent process (created with the first fork call)
      printf("%s: First child of the parent process is running\n", FORK_TWICE);
  }

  else {           // we are child2
    if (id2 == 0)  // second child of the parent process (created with the second fork call)
      printf("%s: Second child of the parent process is running\n", FORK_TWICE);
    else
      printf("%s: Parent process is running\n", FORK_TWICE);
  }
}