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

int main(){    
    int* one_private = (int*)mmap(0, ONE_PAGE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int* two_private = (int*)mmap(0, TWO_PAGE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int* three_private = (int*)mmap(0, THREE_PAGE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    int* one_shared = (int*)mmap(0, ONE_PAGE, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int* two_shared = (int*)mmap(0, TWO_PAGE, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int* three_shared = (int*)mmap(0, THREE_PAGE, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    int ok = munmap(one_private, ONE_PAGE);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(two_private + 4096 / 4, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(three_private + 4096 / 4, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(one_shared, ONE_PAGE);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(two_shared + 4096 / 4, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");

    ok = munmap(three_shared + 4096 / 4, 256);
    ASSERT_TRUE(ok != -1, "munmap failed1 :(");
}