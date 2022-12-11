#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"

int main(){
    int* map = (int*)mmap(0, 4096, PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    map[0] = 5;
    printf("This should be possible\n");
    ASSERT_TRUE(map[0] == 5, "Value not correct, this should have worked!");

    int* map1 = (int*)mmap(0, 4096, PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    printf("This test should crash after this line -> memory already unmapped");
    map1[0] = 5;
    ASSERT_UNREACHABLE("You shouldn't be allowed to write on this page!");
}