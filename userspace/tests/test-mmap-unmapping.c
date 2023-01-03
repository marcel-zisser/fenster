#include "stdio.h"
#include "mman.h"
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"

#define ARR_SIZE 100

int main(){
    int pid = fork();
    if(!pid){
        int* maps[ARR_SIZE];
        for(int i = 0; i < ARR_SIZE; i++){
            maps[i] = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
            ASSERT_TRUE(maps[i] != (int*)-1, "fail");
        }
        exit(0);
    } else {
        waitpid(pid, NULL, NULL);
    }

        int pid2 = fork();
    if(!pid2){
        int* maps[ARR_SIZE];
        for(int i = 0; i < ARR_SIZE; i++){
            maps[i] = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
            ASSERT_TRUE(maps[i] != (int*)-1, "fail");
        }
        for(int i = 0; i < ARR_SIZE; i++){
            int ok = munmap(maps[i], 4096);
            ASSERT_TRUE(ok != -1, "fail");
        }
        exit(0);
    } else {
        waitpid(pid2, NULL, NULL);
    }

    // assert(0 && "This test fails because not all pages are freed");
}