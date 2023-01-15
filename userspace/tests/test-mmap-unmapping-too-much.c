#include "stdio.h"
#include "sys/mman.h"
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "fcntl.h"
#include "sched.h"


void unmapShmObj();
void unmapAnonymous();

int main(){
    int pid = fork();

    if(!pid){
        unmapShmObj();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-unmapping-too-much returned wrong exit code");
    }
    printf("unmapping-too-much shm finished successfully\n");

    pid = fork();

    if(!pid){
        unmapAnonymous();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-unmapping-too-much returned wrong exit code");
    }
    printf("unmapping-too-much anon finished successfully\n");
}

void unmapShmObj(){
    int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed\n");
    printf("fd: %d\n", fd);

    int ok = ftruncate(fd, 4096);
    ASSERT_TRUE(ok != -1, "ftruncate failed\n");

    int* addr = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(addr != (int*)-1, "mmap failed\n");

    ok = munmap(addr, 10*4096);
    ASSERT_TRUE(ok == -1, "munmap succeded altough it should retrun an error\n");

    shm_unlink("/sess");
    close(fd);
}

void unmapAnonymous(){
    int* addr = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    ASSERT_TRUE(addr != (int*)-1, "mmap failed\n");

    int ok = munmap(addr, 10*4096);
    ASSERT_TRUE(ok == -1, "munmap succeded altough it should retrun an error\n");
}