#include "stdio.h"
#include "mman.h"
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"

#define FIRST_NUM 10
#define SECOND_NUM 11
#define THIRD_NUM 12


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
        assert(ret == 0 && "test-shmmap-unmapping-sections-two-process front returned wrong error code");
        printf("unmapping-sections-two-process front succeeded\n");
    }

    pid = fork();
    if(!pid){
        unmapBackSection();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 0 && "test-shmmap-unmapping-sections-two-process back returned wrong error code");
        printf("unmapping-sections-two-process back succeeded\n");
    }

    pid = fork();
    if(!pid){
        unmapMiddleSection();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 0 && "test-shmmap-unmapping-sections-two-process middle returned wrong error code");
        printf("unmapping-sections-two-process middle succeeded\n");
    }
    printf("\nunmapping-sections-two-process succeeded\n");

}

void unmapFrontSection(){
    int pid = fork();
    if(!pid){
        sleep(1);
        int fd = shm_open("/sess", O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");

        int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");
        
        int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
        int* addr3 = addr2 + 2 * 4096 / sizeof(int*);
        printf("addr1 %p\n", addr1);
        printf("addr2 %p\n", addr2);
        printf("addr3 %p\n", addr3);

        ASSERT_TRUE(addr1[0] == FIRST_NUM, "value1 not right!\n");
        ASSERT_TRUE(addr2[0] == SECOND_NUM, "value2 not right!\n");
        ASSERT_TRUE(addr3[0] == THIRD_NUM, "value3 not right!\n");

        shm_unlink("/sess");
        close(fd);
        exit(0);
    } else {
        printf("unmapFrontSection()\n");
        int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");

        int ft = ftruncate(fd, 3*4096);
        ASSERT_TRUE(ft != -1, "ftruncate failed");

        int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");

        int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
        int* addr3 = addr2 + 2 * 4096 / sizeof(int*);
        printf("addr1 %p\n", addr1);
        printf("addr2 %p\n", addr2);
        printf("addr3 %p\n", addr3);

        addr1[0] = FIRST_NUM;
        addr2[0] = SECOND_NUM;
        addr3[0] = THIRD_NUM;
        
        close(fd);

        int unmap1 = munmap(addr1, 4096);
        ASSERT_TRUE(unmap1 != -1, "unmap1 failed");
        printf("unmapped addr1\n");

        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 0 && "unmapping front section failed");

        int unmap2 = munmap(addr2, 2 * 4096);
        ASSERT_TRUE(unmap2 != -1, "unmapping failed");
    }
}

void unmapBackSection(){
    int pid = fork();
    if(!pid){
        sleep(1);
        int fd = shm_open("/sess", O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");

        int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");
        
        int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
        int* addr3 = addr2 + 2 * 4096 / sizeof(int*);
        printf("addr1 %p\n", addr1);
        printf("addr2 %p\n", addr2);
        printf("addr3 %p\n", addr3);

        ASSERT_TRUE(addr1[0] == FIRST_NUM, "value1 not right!\n");
        ASSERT_TRUE(addr2[0] == SECOND_NUM, "value2 not right!\n");
        ASSERT_TRUE(addr3[0] == THIRD_NUM, "value3 not right!\n");

        shm_unlink("/sess");
        close(fd);
        exit(0);
    } else {
        printf("unmapBackSection()\n");
        int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");

        int ft = ftruncate(fd, 3*4096);
        ASSERT_TRUE(ft != -1, "ftruncate failed");

        int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");

        int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
        int* addr3 = addr2 + 2 * 4096 / sizeof(int*);
        printf("addr1 %p\n", addr1);
        printf("addr2 %p\n", addr2);
        printf("addr3 %p\n", addr3);

        addr1[0] = FIRST_NUM;
        addr2[0] = SECOND_NUM;
        addr3[0] = THIRD_NUM;
        
        close(fd);

        int unmap1 = munmap(addr3, 4096);
        ASSERT_TRUE(unmap1 != -1, "unmap1 failed");
        printf("unmapped addr3\n");

        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 0 && "unmapping back section failed");

        int unmap2 = munmap(addr1, 2 * 4096);
        ASSERT_TRUE(unmap2 != -1, "unmapping failed");
    }
}

void unmapMiddleSection(){
    int pid = fork();
    if(!pid){
        sleep(1);
        int fd = shm_open("/sess", O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");

        int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");
        
        int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
        int* addr3 = addr2 + 2 * 4096 / sizeof(int*);
        
        printf("addr1 %p\n", addr1);
        printf("addr2 %p\n", addr2);
        printf("addr3 %p\n", addr3);

        ASSERT_TRUE(addr1[0] == FIRST_NUM, "value1 not right!\n");
        ASSERT_TRUE(addr2[0] == SECOND_NUM, "value2 not right!\n");
        ASSERT_TRUE(addr3[0] == THIRD_NUM, "value3 not right!\n");
        shm_unlink("/sess");
        close(fd);
        exit(0);
    } else {
        printf("unmapMiddleSection()\n");
        int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");

        int ft = ftruncate(fd, 3*4096);
        ASSERT_TRUE(ft != -1, "ftruncate failed");

        int* addr1 = (int*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "mmap failed\n");

        int* addr2 = addr1 + 2 * 4096 / sizeof(int*);
        int* addr3 = addr2 + 2 * 4096 / sizeof(int*);
        printf("addr1 %p\n", addr1);
        printf("addr2 %p\n", addr2);
        printf("addr3 %p\n", addr3);

        addr1[0] = FIRST_NUM;
        addr2[0] = SECOND_NUM;
        addr3[0] = THIRD_NUM;
        
        close(fd);
        int unmap1 = munmap(addr2, 4096);
        ASSERT_TRUE(unmap1 != -1, "unmap1 failed");
        printf("unmapped addr3\n");

        int ret;
        waitpid(pid, &ret, 0);
        assert(ret == 0 && "unmapping middle section failed");

        int unmap2 = munmap(addr1, 1 * 4096);
        ASSERT_TRUE(unmap2 != -1, "unmapping failed");

        int unmap3 = munmap(addr3, 1 * 4096);
        ASSERT_TRUE(unmap3 != -1, "unmapping failed");
    }
}