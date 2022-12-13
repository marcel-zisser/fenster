#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"

#define LEN 4097

int main(){
        printf("There should be another line printed after this!\n");
    int* map = (int*)mmap(0, 10*LEN, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    assert((size_t)map != -1);
    map[0] = 5;
    int* map2 = (int*)mmap((void*)0x2000000cf000, LEN, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    map2[0] = 10;
    int* map3 = (int*)mmap((void*)0x2000000da025, LEN, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    map3[0] = 15;
    ASSERT_TRUE(map[0] == 5, "value not right");
    ASSERT_TRUE(map2[0] == 10, "value not right");
    ASSERT_TRUE(map3[0] == 15, "value not right");
    // getchar();
    int* map4 = (int*)mmap((void*)0x2000000da000, LEN, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    ASSERT_TRUE(map3 != map4, "Those two pointers shouldn't be equal");
    printf("Map3: %p\n", map3);
    printf("Map4: %p\n", map4);
    ASSERT_TRUE(map3[0] == 15, "value not right");
    map4[0] = 20;
    ASSERT_TRUE(map3[0] == 15, "value not right");
    ASSERT_TRUE(map4[0] == 20, "value not right");
    printf("Done\n");
}