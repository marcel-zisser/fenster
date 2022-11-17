#include "stdio.h"
#include "stdlib.h"
#include "assert.h"
#include "./tests/test-suite.h"
#include "pthread.h"
#include "wait.h"

#define BASIC_FORK_TEST "Basic Fork Test"
#define FORK_IN_LOOP "Fork in Loop Test"
#define FORK_TWICE "Fork Twice Test"
#define FORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS "Fork and access parent process page"
#define XFORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS "Fork x times and access parent process page"
#define CREATE_THREAD_AFTER_FORK "Create a thread after forking"

void basicForkTest();
void forkInLoop();
void forkTwice();
void forkAccessParentProcessPage();
void writeOnStack();
void forkForkForkForkForkAccessParentProcessPage();
void forkAndCreateNewThread();

pthread_mutex_t lock;
size_t* global_pointer;

int main(int argc, char **argv)
{
  //basicForkTest();
  //forkInLoop();
  //forkTwice();
  //forkAccessParentProcessPage();
//  forkForkForkForkForkAccessParentProcessPage();
  forkAndCreateNewThread();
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
  printf("END OF TESTCASE\n");
  getchar();
  //ASSERT_TRUE(parent_process_counter == loop_limit, "Wrong forked process count");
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

void forkAccessParentProcessPage(){
  DEBUG(FORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS, "Starting Test\n");
  pthread_t t1;

  pthread_mutex_init(&lock, NULL);
  pthread_mutex_lock(&lock);
  pthread_create(&t1, NULL, (void*(*)(void*))&writeOnStack, NULL);

  for ( int i = 0; i < 1000000000; i++ ){}

  pthread_mutex_unlock(&lock);
  size_t pid = fork();

  for ( int i = 0; i < 1000000000; i++ ){}


  if (pid == 0){
    ASSERT_TRUE(*global_pointer == 45, "ACCESS TO PARENT PAGE FAILED");
    printf("ACCESS TO PARENT PAGE: %lu", *global_pointer);
  }
}

void writeOnStack(){
  size_t var = 45;
  global_pointer = &var;

  pthread_mutex_lock(&lock);
  DEBUG(FORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS, "Thread Dying\n");
}

void forkForkForkForkForkAccessParentProcessPage(){
  DEBUG(XFORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS, "Starting Testcase");
  size_t var = 45;
  global_pointer = &var;

  fork();
  fork();
  fork();
  fork();
  fork();
  fork();

  ASSERT_TRUE(*global_pointer == 45, "ACCESS TO PARENT PAGE FAILED");
}

void simple_function()
{
  printf("TEST\n");
}

void forkAndCreateNewThread()
{
  DEBUG(CREATE_THREAD_AFTER_FORK, "Starting Testcase");
  pthread_t thread;

  int pid = fork();

  if(pid == 0)
  {
    pthread_create(&thread, NULL, PTHREAD_FUNCTION_CAST(&simple_function), NULL);
    sleep(5);
    pthread_join(thread, NULL);
  } else
  {
    waitpid(pid, NULL, NULL);
  }
  pthread_exit(0);
}