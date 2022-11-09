#include "stdio.h"
#include "stdlib.h"
#include "wait.h"
#include "test-suite.h"

#define BASIC_WAITPID_TEST "Basic waitpid Test"
#define WAIT_ON_SELF_TEST "Waiting on itself Test"
#define WAIT_TWICE_TEST "Calling waitpid twice Test"

int basicWaitpidTest();
void waitOnSelf();
void circularWait(); // TODO: implement tomorrow
int callWaitPidTwice();
void storeExitStatus(); // TODO: implement tomorrow
void multipleThreadWait(); // TODO: implement tomorrow

int main(int argc, char **argv)
{
  //basicWaitpidTest();
  //waitOnSelf();
  //callWaitPidTwice();
  storeExitStatus();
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
  printf("Waited for %zu\n", pid1_res);

  size_t pid2_res = waitpid(id2, NULL, NULL);
  printf("Waited for %zu\n", pid2_res);

  return 0;
}

void waitOnSelf()
{
  int ret = (int)waitpid(getpid(), NULL, NULL);
  if (ret == -1)
    printf("%s: Process %zu is attempting to wait on itself\n", WAIT_ON_SELF_TEST, getpid());
  else
    printf("%s: Failed to detect a deadlock in circular waitpid\n", WAIT_ON_SELF_TEST);
}

void circularWait()
{

}

int callWaitPidTwice()
{
  int pid = fork();
  if (pid == -1)
  {
    printf("%s: First call to fork failed\n", WAIT_TWICE_TEST);
    return 1;
  }
  if (pid == 0) {
    sleep(3);
    printf("%s: Finished forking the process (%zu)\n", WAIT_TWICE_TEST, getpid());
    exit(0);
  }

  size_t res1 = waitpid(pid, NULL, NULL);
  size_t res2 = waitpid(pid, NULL, NULL);

  ASSERT_TRUE(res1 == pid, "Failed\n");
  ASSERT_TRUE(res2 == -1, "Failed\n")

  return 0;
}

void storeExitStatus() {

  int status;
  int pid = fork();
  if (pid == 0)
  {
    sleep(2);
    exit(5);
  }

  int ret = waitpid(pid, &status, NULL);
  ASSERT_TRUE(ret == pid, "Waitpid failed to return process id\n");
  printf("Process return value is: %d\n", status);

}


