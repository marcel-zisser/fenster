#include "stdio.h"
#include "stdlib.h"
#include "assert.h"
#include "test-suite.h"
#include "pthread.h"

#define BASIC_FORK_TEST "Basic Fork Test"
#define FORK_IN_LOOP "Fork in Loop Test"
#define FORK_TWICE "Fork Twice Test"

void basicForkTest();
void forkInLoop();
void forkTwice();

int main(int argc, char **argv)
{
  //basicForkTest();
  forkInLoop();
  //forkTwice();
}

void basicForkTest()
{
  DEBUG(BASIC_FORK_TEST, "Starting Testcase\n");

  int id = fork();
  if (id == 0) {
    DEBUG(BASIC_FORK_TEST, "Child Process Running\n");
    exit(id);
  }
  else if (id > 0) {
    DEBUG(BASIC_FORK_TEST, "Parent Process calling exit\n");
  }
  else {
    ASSERT_UNREACHABLE("FORK FAILED")
  }

}

void forkInLoop(){
  int parent_process_counter = 0;
  int loop_limit = 1000;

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

  ASSERT_TRUE(parent_process_counter == loop_limit, "Wrong forked process count");
}

void forkTwice()
{
  int id1 = fork(); // at this point we have parent and child1 = 2 processes
  int id2 = fork(); // at this point we have parent, child1, child2 and child of child1 = 4 processes

  if (id1 == 0) {  // we are either child1 or child of child1
    if (id2 == 0) {  // we are a child of child1 (created with the second fork call)
      DEBUG(FORK_TWICE, "Grandchild Process Running\n");
    } else {           // first child of the parent process (created with the first fork call)
      DEBUG(FORK_TWICE, "First child of the parent process is running\n");
    }

  } else {           // we are child2
    if (id2 == 0) {  // second child of the parent process (created with the second fork call)
      DEBUG(FORK_TWICE, "Second child of the parent process is running\n");
    } else {
      DEBUG(FORK_TWICE, "Parent process is running\n");
    }
  }
}