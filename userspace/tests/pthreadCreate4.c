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
    printf("\nPress Key to start Testcase: Pthread Create (recursive call of pthread_create) (rec-count 200)\n");
    getchar();
    pthread_t thread_id;
    pthread_create(&thread_id, 0, &thread, 0);
    printf("\n###########################################\n####End of main reached - press to exit####\n###########################################\n");
    getchar();
}
