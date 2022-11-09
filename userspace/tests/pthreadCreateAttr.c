//
// Created by marcel on 26.10.22.
//
#include "stdio.h"
#include "pthread.h"
#include "assert.h"


void fun()
{
    printf("This is the function\n");
    return;
}

int main()
{
    pthread_t thread;
    pthread_attr_t attr;
    int retVal;

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    pthread_create(&thread, &attr, (void*(*)(void*))&fun, NULL);

    retVal = pthread_join(thread, NULL);
    printf("RetVal of join: %d\n", retVal);
    assert(retVal == -1);
    return 0;
}