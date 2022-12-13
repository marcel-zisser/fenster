#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#define LEN_WRITE 4096 * 4
#define LEN_UNMAP 1

int main(){
    int* map = (int*)mmap(NULL, LEN_WRITE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(map != (int*)-1);

    for (size_t i = 0; i < LEN_WRITE / sizeof(int); i++)
    {
        map[i] = 5;
    }

    int* second_page = map + 4096 / sizeof(int);
    int* third_page = second_page + 4096 / sizeof(int);
    int* fourth_page = third_page + 4096 / sizeof(int);
    int ok = munmap(second_page, LEN_UNMAP);
    ASSERT_TRUE(ok != -1, "munmap ON MAPPED page failed");
    ASSERT_TRUE(map[5] == 5, "The value is not correct");
    ASSERT_TRUE(third_page[5] == 5, "The value is not correct");
    ok = munmap(fourth_page, LEN_UNMAP);
    ASSERT_TRUE(ok != -1, "munmap on NOT MAPPED (not demanded) page failed")
    printf("This test should crash after this line -> memory already unmapped");
    printf("%d", map[LEN_WRITE / sizeof(int)]);
    ASSERT_UNREACHABLE("This should not be possible");
}