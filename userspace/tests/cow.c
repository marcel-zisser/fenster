#include "unistd.h"
#include "stdio.h"
#include "pthread.h"
#include "wait.h"
#include "tests/test-suite.h"

#define MULTI_THREAD_COW_TEST "Multi-Threading cow test"
#define XFORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS "Fork 5 times and access/write parent process page"


int global = 0;
size_t* global_pointer;
pthread_mutex_t lock;

void multi_threaded_cow_test();
void fork5TimesThenWriteToCOWPages();

int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  // multi_threaded_cow_test();
  fork5TimesThenWriteToCOWPages();
}

void multi_threaded_cow(int i)
{
  pthread_mutex_lock(&lock);

  printf("[%d] Child value: %d\n", i, global);

  printf("To update global press any button. (Please check mem usage)\n");
  getchar();
  global = i + 1;
  printf("To continue press any button. (Please check mem usage)\n");
  getchar();

  pthread_mutex_unlock(&lock);
}

void multi_threaded_cow_test()
{
  DEBUG(MULTI_THREAD_COW_TEST, "Starting testcase")

  int pid = fork();

  if(pid == 0) //child
  {
    pthread_t threads[5];
    pthread_mutex_init(&lock, NULL);
    for(size_t i = 0; i < 5; i++)
    {
      pthread_create(&threads[i], NULL, PTHREAD_FUNCTION_CAST(&multi_threaded_cow), PTHREAD_PARAMETER_CAST(i));
    }

    for(size_t i = 0; i < 5; i++)
    {
      pthread_join(threads[i], NULL);
    }
    ASSERT_TRUE(global != 0, "Global should have changed")
    pthread_mutex_destroy(&lock);
    exit(0);
  }
  else //parent
  {
    waitpid(pid, NULL, NULL);
    printf("Parent value: %d\n", global);
    ASSERT_TRUE(global == 0, "Global should not have changed")
  }
}

void fork5TimesThenWriteToCOWPages(){
  DEBUG(XFORK_AND_ACCESS_PAGE_OF_PARENT_PROCESS, "Starting Testcase");
  size_t var = 45;
  global_pointer = &var;

  int parent_pid = getpid();

  int child_ids[5];
  for (int i = 0; i < 5; ++i) {
    int id = fork();

    if (getpid() == parent_pid) {
      child_ids[i] = id;
    }
  }

  if (getpid() == parent_pid) {
    for (int i = 0; i < 5; ++i) {
      int status;
      waitpid(child_ids[i], &status, NULL);
    }
    ASSERT_TRUE(*global_pointer == var, "value in parent process was changes although writes from child should affect the parent");
  } else {
      *global_pointer = 3;
  }
}