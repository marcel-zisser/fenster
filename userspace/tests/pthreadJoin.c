//
// Created by ema265 on 10.10.22.
//

#include "stdio.h"
#include "pthread.h"

void* routine()
{
    printf("Hello from the second thread\n");
    // TODO: call pthread_exit with interesting return value
    return (void*)25;
}

int main(int argc, char **argv)
{
    pthread_t thread_id;
    int t1 = pthread_create(&thread_id, NULL, &routine, NULL);

    if(t1 != 0)
    {
        printf("pthread_create failed\n");
        return 1;
    }

    void *return_value;
    t1 = pthread_join(thread_id, &return_value);

    if(t1 != 0)
    {
        printf("pthread_join failed\n");
        return 1;
    }
    else
        printf("pthread_join succeeded and the return value is %ld\n", (size_t)return_value);

    return 0;
}

