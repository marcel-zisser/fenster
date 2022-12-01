#include "stdio.h"
#include "pthread.h"
#include "./tests/test-suite.h"

//---------------------------------------------------------------------------------------------------------------------
#define BASIC_JOIN_TEST "Basic Join Test"
void basicJoin();
void* basicJoinThread();

int main(){
  pthread_t id = 0;
  int ret = pthread_create(&id, NULL, PTHREAD_FUNCTION_CAST(basicJoinThread), PTHREAD_PARAMETER_CAST(0));
  ASSERT_TRUE(ret == 0, "pthread_create failed");
  ASSERT_TRUE(id, "pthread_create did not store an id")

  void *return_value;
  ret = pthread_join(id, &return_value);
  ASSERT_TRUE(ret == 0, "pthread_join failed");
  ASSERT_TRUE(return_value == (void*)25, "pthread_join returned incorrect return from joinee");
}

void* basicJoinThread()
{
    DEBUG(BASIC_JOIN_TEST, "Hello from the second thread");
    return PTHREAD_PARAMETER_CAST(25);
}