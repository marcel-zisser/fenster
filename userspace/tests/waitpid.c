#include "stdio.h"
#include "stdlib.h"
#include "wait.h"
#include "pthread.h"
#include "./tests/test-suite.h"

#define BASIC_WAITPID_TEST "Basic waitpid Test"
#define WAIT_ON_SELF_TEST "Waiting on itself Test"
#define WAIT_TWICE_TEST "Calling waitpid twice Test"
#define CIRCULAR_WAIT_TEST "Circular call to waitpid Test"
#define PROCESS_OF_WAITING_THREAD_DIES_TEST "Process of Waiting Thread Dies Test"

int basicWaitpidTest();
void waitOnSelf();
void circularWait();
int callWaitPidTwice();
void storeExitStatus();
void processOfWaitingThreadsDies();


int main(int argc, char **argv) {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  // basicWaitpidTest();
  // waitOnSelf();
  // callWaitPidTwice();
  // storeExitStatus();
  // circularWait();
  processOfWaitingThreadsDies();
}

int basicWaitpidTest()
{
  int id1 = fork();
  if (id1 == -1)
  {
    DEBUG(BASIC_WAITPID_TEST, "First call to fork failed");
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
    DEBUG(BASIC_WAITPID_TEST, "Second call to fork failed");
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
  DEBUG(WAIT_ON_SELF_TEST, "Failed to detect a deadlock in circular waitpid");
}

void circularWait()
{
  size_t ret0 = 0, ret1 = 0, ret2 = 0;
  size_t parent_process_id = getpid();

  int pid1 = fork();
  ASSERT_TRUE(pid1 != -1, "First fork failed");

  if(pid1 == 0) {
    DEBUG(CIRCULAR_WAIT_TEST, "We are running in the first child process");
    ret0 = waitpid(parent_process_id, NULL, NULL);
    printf("Return value waitpid - first child call: %zu\n", ret0);
    exit(1);
  }

  int pid2 = fork();
  ASSERT_TRUE(pid2 != -1, "Second fork failed");

  if(pid2 == 0)
  {
    DEBUG(CIRCULAR_WAIT_TEST, "We are running in the second child process");
    ret1 = waitpid(pid1, NULL, NULL);
    printf("Return value waitpid - second child call: %zu\n", ret1);
    exit(2);
  }

  if(getpid() == parent_process_id)
  {
    DEBUG(CIRCULAR_WAIT_TEST, "We are running in the parent process");
    ret2 = waitpid(pid2, NULL, NULL);
    printf("Return value waitpid - parent process call: %zu\n", ret2);
    exit(3);
  }

  ASSERT_TRUE((ret0 == -1) || (ret1 == -1) || (ret2 == -1), "Circular deadlock has not been detected!\n");
}

int callWaitPidTwice()
{
  int pid = fork();
  if (pid == -1)
  {
    DEBUG(WAIT_TWICE_TEST, "First call to fork failed");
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

void threadWaitingOnProcess(size_t pid) {
  DEBUG(PROCESS_OF_WAITING_THREAD_DIES_TEST, "Child process thread will now wait on the parent process");
  waitpid(pid, NULL, 0); // after being woken up, the thread should be caceled at the end of the syscall

  ASSERT_UNREACHABLE("Thread did not die, although its own process died");
}

void processOfWaitingThreadsDies() {
  long num_of_processes_to_wait_on = 20;

  long child_pids[num_of_processes_to_wait_on];

  for (int i  = 0; i < num_of_processes_to_wait_on; ++i) {
    child_pids[i] = fork();
    ASSERT_TRUE(child_pids[i] != -1, "Fork failed");

    if (!child_pids[i]) {
      DEBUG(PROCESS_OF_WAITING_THREAD_DIES_TEST, "Child is sleeping");
      sleep(5);
      DEBUG(PROCESS_OF_WAITING_THREAD_DIES_TEST, "Child is exiting");
      exit(0);
      ASSERT_UNREACHABLE("Process should die after calling exit");
    }
    else {
      pthread_t unused;
      long ret = pthread_create(&unused, NULL, PTHREAD_FUNCTION_CAST(threadWaitingOnProcess), PTHREAD_PARAMETER_CAST(child_pids[i]));
      ASSERT_TRUE(ret != -1, "pthread_create failed");
    }
  }

  DEBUG(PROCESS_OF_WAITING_THREAD_DIES_TEST, "Parent is exiting (no child process should have died yet)");
  exit(0);
  ASSERT_UNREACHABLE("Process should die after calling exit");
}


