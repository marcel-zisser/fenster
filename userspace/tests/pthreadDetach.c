//
// Created by marcel on 19.10.22.
//

#include "stdio.h"
#include "pthread.h"
#include "assert.h"

void fun()
{
    for (int i = 0; i < 1000; i++)
    {
        printf("%d\n", i);
    }
}

int main()
{
    pthread_t thread;

    pthread_create(&thread, NULL, (void*(*)(void*))&fun, NULL);
    pthread_detach(thread);

    assert(pthread_join(thread, NULL) == -1);

    exit(0);

}