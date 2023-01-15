#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"
#include "wait.h"

#define LENGTH 10000 * 4096

void onDemand();

int main(){
    int pid = fork();

    if(!pid){
        onDemand();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-shm-open-on-demand-mapping returned wrong exit code");
    }
    printf("on-demand-mapping finished successfully\n");
}

void onDemand(){
    char *path = "/abcd";
    int pid = fork();

    if(!pid){
        sleep(1);
        int fd = shm_open(path, O_RDWR, 0);
        int* addr1 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "allocing a lot of memory failed");

        for(int i = 0; i < LENGTH / 4; i += 10000 * sizeof(int)){
            ASSERT_TRUE(addr1[i] == 10, "on demand mapped value not right");
        }

        for(int i = 1000; i < LENGTH / 4; i += 10000 * sizeof(int)){
            addr1[i] = 20;
            printf("%d / %d\n", i, LENGTH / 4);
        }
        exit(0);

    } else {
        int fd = shm_open(path, O_RDWR | O_CREAT, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        printf("shm_open succeded\n");

        int ok = ftruncate(fd, 10000 * 4096);
        ASSERT_TRUE(ok != -1, "allocing a lot of memory failed");
        int* addr1 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (int*)-1, "allocing a lot of memory failed");


        for(int i = 0; i < LENGTH / 4; i += 10000 * sizeof(int)){
            addr1[i] = 10;
            printf("%d / %d\n", i, LENGTH / 4);
        }

        for(int i = 0; i < LENGTH / 4; i += 10000 * sizeof(int)){
            ASSERT_TRUE(addr1[i] == 10, "on demand mapped value not right");
        }
        shm_unlink(path);
        waitpid(pid,0,0);
        for(int i = 1000; i < LENGTH / 4; i += 10000 * sizeof(int)){
            ASSERT_TRUE(addr1[i] == 20, "ups\n");
        }
    }
}

