#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#define LEN_WRITE 4096
#define LEN_UNMAP 1000

int main(){
    int* map = (int*)mmap(NULL, LEN_WRITE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    ASSERT_TRUE(map != (int*)-1, "mapping memory segment failed");

    for (size_t i = 0; i < LEN_WRITE / sizeof(int); i++)
    {
        map[i] = i;
    }
    int ok = munmap(map, LEN_UNMAP);
    ASSERT_TRUE(ok != -1, "munmap failed");
    printf("This test should crash after this line -> memory already unmapped");
    printf("%d", map[0]);
    ASSERT_UNREACHABLE("This should not be possible");
}