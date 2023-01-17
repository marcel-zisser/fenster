#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
// #include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"

#define LENGTH 100 * 4096
 
void mmapInChildAndParent();

int main(){    
    
    int pid = fork();
    if(!pid){
        mmapInChildAndParent();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-fork-shard-private returned wrong exit code");
    }
    printf("fork-shared-private finished successfully\n");
}

void mmapInChildAndParent(){
    // int* map1 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    char* map2 = (char*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    // printf("map1: %p\n", map1);
    printf("both: %p\n", map2);

    for(size_t i = 0; i < 100; i++){
        map2[i * 4096] = 10;
    }
    
    int id = fork();
    if(!id){
        sleep(1);
        char* map3 = (char*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        printf("child: %p\n", map3);
        for(int i = 0; i < 100; i++){
            assert(map2[i * 4096] == 10);
        }

        for(int i = 0; i < 100; i++){
            map3[i * 4096] = 20;
        }

        for(int i = 0; i < 100; i++){
            assert(map2[i * 4096] == 10);
        }
        exit(0);
    } else {
        for(int i = 0; i < 100; i++){
            assert(map2[i * 4096] == 10);
        }
        int ret;
        waitpid(id, &ret, NULL);
        assert(ret == 0 && "test-mmap-fork-shard-private returned wrong exit code");
    }
    exit(0);
}