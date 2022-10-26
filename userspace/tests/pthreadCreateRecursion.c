#include "pthread.h"
#include "stdio.h"

void* thread(void* value) {
    static long count = 200;
    if(!count--) {
        goto exit;
    }

    pthread_t thread_id;
    pthread_create(&thread_id, 0, &thread, 0);

exit:
    return (void*)count;
}

int main(void)
{
    pthread_t thread_id;
    pthread_create(&thread_id, 0, &thread, 0);
    getchar();
}
