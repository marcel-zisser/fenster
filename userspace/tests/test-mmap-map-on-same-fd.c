#include "stdio.h"
#include "mman.h"
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"

void mapOnSameFD();

int main(){
    int pid = fork();

    if(!pid){
        mapOnSameFD();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-map-on-same-fd returned wrong exit code");
    }
    printf("map-on-same-fd finished successfully\n");
}

void mapOnSameFD(){
     printf("fork-shared-private finished successfully\n");
    int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed\n");
    printf("fd: %d\n", fd);

    int ok = ftruncate(fd, 4096);
    ASSERT_TRUE(ok != -1, "ftruncate failed\n");

    int* addr1 = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");
    printf("addr1 %p\n", addr1);

    int* addr2 = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(addr2 != (int*)-1, "mmap failed\n");
    printf("addr2 %p\n", addr2);

    addr1[0] = 10;

    ASSERT_TRUE(addr1[0] == 10, "wrong value :(\n");
    ASSERT_TRUE(addr2[0] == 10, "wrong value :(\n");
    
    printf("before unmapping addr1: %d\n", addr1[0]);
    printf("before unmapping addr2: %d\n", addr2[0]);

    ok = munmap(addr1, 4096);
    ASSERT_TRUE(ok != -1, "munmap failed\n");

    ASSERT_TRUE(addr2[0] == 10, "addr2 shouldnt have been unmapped and the value shouldt still be 10 :(\n");
    printf("After unmapping addr1, addr2: %d\n", addr2[0]);

    ok = munmap(addr2, 4096);

    shm_unlink("/sess");
}