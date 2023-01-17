#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"

#define LENGTH 500
 
void forkSharedPrivate();

int main(){    
    int pid = fork();

    if(!pid){
        forkSharedPrivate();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-fork-shard-private returned wrong exit code");
    }
    printf("fork-shared-private finished successfully\n");
}

void forkSharedPrivate(){
    int* map1 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int* map2 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int* map3 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int* map4 = (int*)mmap(0, LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    printf("map1: %p\n", map1);
    printf("map2: %p\n", map2);
    printf("map3: %p\n", map3);
    printf("map4: %p\n", map4);

    map3[0] = 5;
    
    int id = fork();
    map1[0] = 5;
    map4[0] = 1;
    if(!id){
        map1[0] = 10;
        map2[0] = 10;
        map3[0] = 10;
        map4[0] = 10;
        printf("child1 %d\n", ((int*)map1)[0]);
        printf("child2 %d\n", ((int*)map2)[0]);
        printf("child3 %d\n", ((int*)map3)[0]);
        printf("child4 %d\n", ((int*)map4)[0]);

        ASSERT_TRUE(map1[0] == 10, "child cow wasn't correctly done\n");
        ASSERT_TRUE(map2[0] == 10, "value wasn't right\n");
        ASSERT_TRUE(map3[0] == 10, "value wasn't right\n");
        ASSERT_TRUE(map4[0] == 10, "value wasn't right\n");
        exit(0);
    } else {
        sleep(1);
        printf("parent1 %d\n", ((int*)map1)[0]);
        printf("parent2 %d\n", ((int*)map2)[0]);
        printf("parent3 %d\n", ((int*)map3)[0]);
        printf("parent4 %d\n", ((int*)map4)[0]);

        ASSERT_TRUE(map1[0] == 5, "parent cow wasn't correctly done\n");
        ASSERT_TRUE(map2[0] == 10, "MAP_SHARED wasn't correctly done (page got mapped in child process)\n");
        ASSERT_TRUE(map3[0] == 10, "MAP_SHARED wasn't correctly done (page got mapped before fork)\n");
        ASSERT_TRUE(map4[0] == 10, "MAP_SHARED wasn't correctly done (page got mapped after fork)\n");
        
        int ret;
        waitpid(id, &ret, NULL);
        assert(ret == 0 && "test-mmap-fork-shard-private returned wrong exit code");
    }
    exit(0);
}