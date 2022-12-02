#include "stdio.h"
#include "pthread.h"
#include "./tests/test-suite.h"

#define CREATED_THREADS_CREATING_THREADS "Created threads create even more threads Test"

int global = 0;

void basic_function(){
  global = 1;
}

void function_to_create_more_threads(size_t num_of_threads)
{
  pthread_t threads[num_of_threads/10];
  int create_retVal = 0;
  int retVal = 0;

  for(int i = 0; i < num_of_threads/10; i++) {
    create_retVal = pthread_create(&threads[i], NULL, ((void *(*)(void *)) &basic_function), NULL);
    ASSERT_TRUE(create_retVal != -1, "Thread creation failed, although it shouldn't.")
  }

  for(int i = 0; i < num_of_threads/10; i++) {
    pthread_join(threads[i], (void *) &retVal);
    ASSERT_TRUE(retVal != -1, "Thread did not return correct value. (Implicit exit call).")
  }
}

int main(){
  DEBUG(CREATED_THREADS_CREATING_THREADS, "Starting Testcase\n")

  size_t number_of_threads = 50;
  pthread_t threads[number_of_threads];
  int create_retVal = 0;
  int retVal = 0;

  for(int i = 0; i < number_of_threads; i++) {
    create_retVal = pthread_create(&threads[i], NULL, ((void *(*)(void *)) &function_to_create_more_threads), (void*)number_of_threads);
    ASSERT_TRUE(create_retVal != -1, "Thread creation failed, although it shouldn't.")
  }

  for(int i = 0; i < number_of_threads; i++) {
    pthread_join(threads[i], (void *) &retVal);
    ASSERT_TRUE(retVal != -1, "Thread did not return correct value. (Implicit exit call).")
  }
}