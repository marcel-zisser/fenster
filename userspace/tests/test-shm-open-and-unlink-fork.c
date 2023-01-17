#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"
#include "wait.h"

void openAndUnlink();

int main(){
    int pid = fork();

    if(!pid){
        openAndUnlink();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-open-and-unlink returned wrong exit code");
    }
    printf("open-and-unlink finished successfully\n");
}

void openAndUnlink(){
    char* path = "/abcd";
    int pid = fork();
    if(!pid){
        sleep(1);
        int fd = shm_open(path, O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        if(fd){
            printf("Shm_obj '%s' found, good job :)\n", path);
        }
        int ok = shm_unlink(path);
        ASSERT_TRUE(ok != -1, "shm_unlink failed");
        printf("Child done\n");
        exit(0);
    } else {
        int fd = shm_open(path, O_RDWR | O_CREAT, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        if(fd){
            printf("Shm_obj '%s' created\n", path);
        }
        sleep(2);
        fd = shm_open(path, O_RDWR, 0);
        ASSERT_TRUE(fd == -1, "shm_open shouldnt be possible here");
        printf("Reopening a shm_obj without O_CREAT was not possible\n");

        int ok = shm_unlink(path);
        ASSERT_TRUE(ok == -1, "unlink is not possible an already unlinked shm obj");
        printf("Parent done\n");
    }
}