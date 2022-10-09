#include "pthread.h"

void* thread(void* values) {
    static long count = 200;
    if(!count--) {
        goto exit;
    }

    pthread_t thread_id;

    long** stack_values = (long**)values;
    ++(*stack_values[0]); // access first threads stack
    ++(*stack_values[0]); // access previous threads stack

    long value = 0;
    stack_values[1] = &value; // set an address in my (current thread) stack
    pthread_create(&thread_id, 0, &thread, (void*)&value);

exit:
  return (void*)count;
}

int main(void)
{   
    pthread_t thread_id;

    long value = 0;
    long* values[2] = {&value, &value};
    pthread_create(&thread_id, 0, &thread, (void*)&values);
}
