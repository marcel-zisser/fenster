#include "stdio.h"
#include "stdlib.h"
#include "assert.h"
#include "sched.h"
#include "./tests/test-suite.h"

#define BASIC_FORK_TEST "Basic Fork Test"


int main(){
  DEBUG(BASIC_FORK_TEST, "Starting Testcase\n");
  size_t var = 5;
  int id = fork();
  if (id == 0) {
    DEBUG(BASIC_FORK_TEST, "Child Process Running\n");
    ASSERT_TRUE(var == 5, "Parent Process value after fork is not valid");
    sched_yield();
    var = 10;
    sched_yield();
    ASSERT_TRUE(var == 10, "Child process value after setting it is not valid");
    exit(id);
  }
  else if (id > 0) {
    DEBUG(BASIC_FORK_TEST, "Parent Process calling exit\n");
    ASSERT_TRUE(var == 5, "Parent Process value after fork is not valid");
    sched_yield();
    var = 15;
    sched_yield();
    ASSERT_TRUE(var == 15, "Parent process value after setting it is not valid");
  }
  else {
    ASSERT_UNREACHABLE("FORK FAILED")
  }
}