#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"
#include "wait.h"
#include "sched.h"

#define LENGTH 10000 * 4096
#define INCREASE_INDEX (100)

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
        ASSERT_TRUE(fd != -1, "child shm_open failed\n");

        char* addr1 = (char*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (char*)-1, "allocing a lot of memory failed");

        while(addr1[0] != 100){
            sched_yield();
        }
        addr1[0] = 10;
        for(int i = 1; i < LENGTH / 4096; i += INCREASE_INDEX){
            ASSERT_TRUE(addr1[i * 4096] == 10, "on demand mapped value not right\n");
        }

        for(int i = LENGTH / (2*4096); i < LENGTH / 4096; i += INCREASE_INDEX){
            addr1[i * 4096] = 20;
            // printf("%d / %d\n", i, LENGTH / 4);
        }
        exit(0);

    } else {
        int fd = shm_open(path, O_RDWR | O_CREAT, 0);
        ASSERT_TRUE(fd != -1, "parent shm_open failed\n");
        printf("shm_open succeded\n");

        int ok = ftruncate(fd, 10000 * 4096);
        ASSERT_TRUE(ok != -1, "allocing a lot of memory failed");
        char* addr1 = (char*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(addr1 != (char*)-1, "allocing a lot of memory failed");


        for(int i = 1; i < LENGTH / 4096; i += INCREASE_INDEX){
            addr1[i * 4096] = 10;
        }
        addr1[0] = 100;

        for(int i = 1; i < LENGTH / 4096; i += INCREASE_INDEX){
            ASSERT_TRUE(addr1[i * 4096] == 10, "parent: on demand mapped value not right\n");
        }
        waitpid(pid,0,0);
        shm_unlink(path);
        for(int i = LENGTH / (2*4096); i < LENGTH / 4096; i += INCREASE_INDEX){
            ASSERT_TRUE(addr1[i * 4096] == 20, "ups\n");
        }
    }
}

