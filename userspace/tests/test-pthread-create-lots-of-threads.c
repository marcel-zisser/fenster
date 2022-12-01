#include "stdio.h"
#include "pthread.h"
#include "./tests/test-suite.h"

#define CREATE_LOTS_OF_THREADS "Creation of a lot of threads Test"

size_t global = 0;

void basic_function(){
  global = 1;
}

int main(){
  DEBUG(CREATE_LOTS_OF_THREADS, "Starting Testcase\n")

  int number_of_threads = 50;
  pthread_t threads[number_of_threads];
  int create_retVal = 0;
  int retVal = 0;

  for(int i = 0; i < number_of_threads; i++) {
    create_retVal = pthread_create(&threads[i], NULL, ((void *(*)(void *)) &basic_function), NULL);
    ASSERT_TRUE(create_retVal != -1, "Thread creation failed, although it shouldn't.")
  }

  for(int i = 0; i < number_of_threads; i++) {
    pthread_join(threads[i], (void *) &retVal);
    ASSERT_TRUE(retVal != -1, "Thread did not return correct value. (Implicit exit call).")
  }
}