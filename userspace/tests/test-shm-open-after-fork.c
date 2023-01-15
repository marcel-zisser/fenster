#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"
#include "wait.h"

void openAfterFork();

int main(){
    int pid = fork();

    if(!pid){
        openAfterFork();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-open-after-fork returned wrong exit code");
    }
    printf("open-after-fork finished successfully\n");
}

void openAfterFork(){
    char* path = "/abcd";
    int pid = fork();
    if(!pid){
        sleep(1);
        int fd = shm_open(path, O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        if(fd){
            printf("Shm_obj '%s' found, good job :)\n", path);
        }
    } else {
        int fd = shm_open(path, O_RDWR | O_CREAT, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        if(fd){
            printf("Shm_obj '%s' created\n", path);
        }
        waitpid(pid, 0, 0);
    }
}