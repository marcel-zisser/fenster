//
// Created by marcel on 16.10.22.
//

#include <stdio.h>
#include "pthread.h"
#include "assert.h"

#define THREADCOUNT 20

int global = 0;
pthread_spinlock_t  lock;

void increaseGlobal()
{
    pthread_spin_lock(&lock);
    for ( int i = 0; i < 10000000; i++ )
    {
      global = global + 1;
    }
    assert(global == 10000000);
    global = 0;
    pthread_spin_unlock(&lock);
}

int main()
{
    pthread_t threadList[THREADCOUNT];
    pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE);
    void* retVal;

    for(int i = 0; i < THREADCOUNT; i++)
    {
        pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
    }

    for(int i = 0; i < THREADCOUNT; i++)
    {
        pthread_join(threadList[i], &retVal);
        //printf("Join retVal: %d\n", pthread_join(threadList[i], &retVal));
    }

    pthread_spin_destroy(&lock);

    printf("[MAIN] Global is: %d\n", global);
}