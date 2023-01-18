#include "stdio.h"
#include "mman.h"
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"

void unmapFrontSection();
void unmapBackSection();
void unmapMiddleSection();

int main(){
    // unmapFrontSection();
    // unmapBackSection();
    // unmapMiddleSection();
    int pid = fork();
    if(!pid){
        unmapFrontSection();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 666 && "unmapping section one process front failed");
        printf("unmapping section front succeed\n");
    }

    pid = fork();
    if(!pid){
        unmapBackSection();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 666 && "unmapping section one process back failed");
        printf("unmapping section back succeed\n");
    }

    pid = fork();
    if(!pid){
        unmapMiddleSection();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 666 && "unmapping section one process middle failed");
        printf("unmapping section middle succeed\n");
    }
}

void unmapFrontSection(){
    printf("unmapFrontSection()\n");
    int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");

    int ft = ftruncate(fd, 3*4096);
    ASSERT_TRUE(ft != -1, "ftruncate failed");


    int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");
    printf("addr1 %p\n", addr1);

    int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
    printf("addr2 %p\n", addr2);
    int* addr3 = addr2 + 2 * 4096 / sizeof(int*);
    printf("addr3 %p\n", addr3);
    addr2[0] = 10;
    addr3[0] = 10;

    int unmap1 = munmap(addr1, 4096);
    ASSERT_TRUE(unmap1 != -1, "unmap1 failed");
    printf("unmapped addr1\n");

    shm_unlink("/sess");
    close(fd);
    
    ASSERT_TRUE(addr2[0] == 10, "wrong value\n");
    ASSERT_TRUE(addr3[0] == 10, "wrong value\n");


    printf("%d\n", addr1[0]);
    ASSERT_UNREACHABLE("addr1 is unmapped and shouldn't be accessible\n");
}

void unmapBackSection(){
    printf("\n\nunmapBackSection()\n");
    int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");

    int ft = ftruncate(fd, 3*4096);
    ASSERT_TRUE(ft != -1, "ftruncate failed");


    int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");
    printf("addr1 %p\n", addr1);

    int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
    printf("addr2 %p\n", addr2);
    int* addr3 = addr2 + 2 * 4096 / sizeof(int*);

    addr1[0] = 10;
    addr2[0] = 10;

    int ok = munmap(addr3, 4096);
    ASSERT_TRUE(ok != -1, "munmap failed");

    shm_unlink("/sess");
    close(fd);

    ASSERT_TRUE(addr1[0] == 10, "wrong value\n");
    ASSERT_TRUE(addr2[0] == 10, "wrong value\n");

    printf("%d\n", addr3[0]);
    ASSERT_UNREACHABLE("addr3 is unmapped and shouldn't be accessible\n");
}

void unmapMiddleSection(){
    printf("\n\nunmapMiddleSection()\n");
    int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");

    int ft = ftruncate(fd, 3*4096);
    ASSERT_TRUE(ft != -1, "ftruncate failed");


    int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");
    printf("addr1 %p\n", addr1);

    int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
    printf("addr2 %p\n", addr2);
    int* addr3 = addr2 + 2 * 4096 / sizeof(int*);

    addr1[0] = 10;
    addr3[0] = 10;

    int ok = munmap(addr2, 4096);
    ASSERT_TRUE(ok != -1, "munmap failed");

    shm_unlink("/sess");
    close(fd);

    ASSERT_TRUE(addr1[0] == 10, "wrong value\n");
    ASSERT_TRUE(addr3[0] == 10, "wrong value\n");

    printf("%d\n", addr2[0]);
    ASSERT_UNREACHABLE("addr2 is unmapped and shouldn't be accessible\n");
}