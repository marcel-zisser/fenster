//
// Created by marcel on 01.11.22.
//

#include "pthread.h"
#include "stdio.h"

void async_fun()
{
  int oldtype;
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, &oldtype);

  while(1)
  {
    oldtype++;
  }

}

int main()
{
  pthread_t thread;
  void* retval;

  pthread_create(&thread, NULL, (void*(*)(void*))&async_fun, NULL);
  printf("[MAIN] Cancellation will now be requested. Press a button to continue\n");
  getchar();
  pthread_cancel(thread);

  pthread_join(thread, &retval);
  printf("[MAIN] Return value from thread: %p\n", retval);
}