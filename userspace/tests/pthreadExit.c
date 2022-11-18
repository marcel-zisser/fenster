#include "pthread.h"
#include "stdio.h"

void thread(void* value) {
  *((long*)value) += 3;
  pthread_exit( (void*)value);
}

int main(void)
{
  //pthread_exit has the same functionality as a thread returning from a function - as it gets implicitly called.
  //it gets tested with basically all testcases that involve threads exiting (especially join)
  pthread_t thread_id;
  long value = 2;
  pthread_create(&thread_id, 0, (void*(*)(void*))thread, &value);
  getchar();
}

