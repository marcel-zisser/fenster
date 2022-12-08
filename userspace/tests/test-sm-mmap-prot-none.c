#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"

int main(){
    int* map = (int*)mmap(0, 4096, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    map[0] = 5;
    ASSERT_UNREACHABLE("You shouldn't be able to access this memory region");  
}