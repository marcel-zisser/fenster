#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
// #include <errno.h>
// #include <string.h>

#define ONE_PAGE 256
#define TWO_PAGE (1 * 4096 + 256)
#define THREE_PAGE (2 * 4096 + 256)

void unmapping2();

int main(){    
    int pid = fork();

    if(!pid){
        unmapping2();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-mmap-unmapping2 returned wrong exit code");
    }
    printf("unmapping2 finished successfully\n");
}

void unmapping2(){
    char* one_private = (char*)mmap(0, ONE_PAGE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    char* two_private = (char*)mmap(0, TWO_PAGE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    char* three_private = (char*)mmap(0, THREE_PAGE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    char* one_shared = (char*)mmap(0, ONE_PAGE, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    char* two_shared = (char*)mmap(0, TWO_PAGE, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    char* three_shared = (char*)mmap(0, THREE_PAGE, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    int ok = munmap(one_private, ONE_PAGE);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(two_private + 4096, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(three_private + 4096, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(one_shared, ONE_PAGE);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(two_shared + 4096, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(three_shared + 4096, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");
}