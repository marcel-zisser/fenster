//
// Created by marcel on 16.10.22.
//

#include <stdio.h>
#include "pthread.h"
#include "assert.h"

int global = 0;
pthread_spinlock_t  lock;

void increaseGlobal()
{
    pthread_spin_lock(&lock);
    global = global + 1;
    printf("Increased global to: %d\n", global);
    pthread_spin_unlock(&lock);
}

int main()
{
    pthread_t threadList[1000];
    pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE);
    void* retVal;

    for(int i = 0; i < 1000; i++)
    {
        pthread_create(&threadList[i], NULL, (void*(*)(void*))&increaseGlobal, NULL);
    }

    for(int i = 0; i < 1000; i++)
    {
        printf("Join retVal: %d\n", pthread_join(threadList[i], &retVal));
    }

    pthread_spin_destroy(&lock);

    printf("[MAIN] Global is: %d\n", global);
    assert(global == 1000);
}