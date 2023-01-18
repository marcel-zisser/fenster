#include "stdio.h"
#include "mman.h"
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"

#define LENGTH 10000 * 4096

void onDemandMapping();

int main(){
    int pid = fork();

    if(!pid){
        onDemandMapping();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-shm-open-on-demand-mapping returned wrong exit code");
    }
    printf("on-demand-mapping finished successfully\n");
}

void onDemandMapping(){
    int* addr1 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int* addr2 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int* addr3 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    for(int i = 0; i < LENGTH / 4; i += 10000 * sizeof(int)){
        addr1[i] = 10;
        addr2[i] = 10;
        addr3[i] = 10;
        printf("%d / %d\n", i, LENGTH / 4);
    }

    for(int i = 0; i < LENGTH / 4; i += 10000 * sizeof(int)){
        ASSERT_TRUE(addr1[i] == 10, "on demand mapped value not right");
        ASSERT_TRUE(addr2[i] == 10, "on demand mapped value not right");
        ASSERT_TRUE(addr3[i] == 10, "on demand mapped value not right");
    }

    for(size_t addr = (size_t)addr1; addr < (size_t)LENGTH; addr+= 3 * 4096){
        munmap((void*)addr, 500);
    }
}