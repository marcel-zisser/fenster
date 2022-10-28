#include "stdio.h"
#include "pthread.h"

#define NUMBER_OF_JOINERS 30

pthread_t joinee_id;

void* joinee(void* useless)
{
    printf("Joinee started\n");
    for(unsigned long long i = 0; i < 1000000000ULL; ++i); // replace with sleep later
    return PTHREAD_PARAMETER_CAST(25);
}

void* joiner(void* joiner_id)
{
  printf("Joiner %ld started\n", (long)joiner_id);

  void* ret = (void*)-1;
  pthread_join((pthread_t)joinee_id, &ret);

  printf("Joiner %ld recieved return value %ld\n", (long)joiner_id, (long)ret);
  return PTHREAD_PARAMETER_CAST(0);
}

int main(int argc, char **argv)
{
  pthread_create(&joinee_id, NULL, PTHREAD_FUNCTION_CAST(joinee), PTHREAD_PARAMETER_CAST(0));
  printf("Joinee ID: %zu\n", joinee_id);

  for(long joiner_id = 0; joiner_id < NUMBER_OF_JOINERS; ++joiner_id) {
    pthread_t useless;
    pthread_create(&useless, NULL, PTHREAD_FUNCTION_CAST(joiner), PTHREAD_PARAMETER_CAST(joiner_id));
    printf("Joiner ID: %zu\n", useless);
  }

  printf("Main exiting\n");
  pthread_exit(PTHREAD_PARAMETER_CAST(0));
}

