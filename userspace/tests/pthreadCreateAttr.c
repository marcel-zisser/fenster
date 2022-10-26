//
// Created by marcel on 26.10.22.
//
#include "stdio.h"
#include "pthread.h"


void fun()
{
    printf("This is the function\n");
    return;
}

int main()
{
    pthread_t thread;
    pthread_attr_t attr;
    void* retVal;

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    pthread_create(&thread, &attr, (void*(*)(void*))&fun, NULL);

    printf("RetVal of join: %d\n", pthread_join(thread, &retVal));
    return 0;
}