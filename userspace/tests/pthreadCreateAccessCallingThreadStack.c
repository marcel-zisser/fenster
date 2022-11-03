#include "pthread.h"
#include "stdio.h"

void* thread(void* value) {
    *((long*)value) += 3;
    return (void*)value;
}

int main(void)
{   
    pthread_t thread_id;
    long value = 2;
    pthread_create(&thread_id, 0, &thread, &value);
    getchar();
}

