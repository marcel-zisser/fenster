#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#define LEN (10*4096 + 1)


int main(){
    for (size_t i = 0; i < 10; i++)
    {
        /* code */
        int* map = (int*)mmap(0, LEN, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        int* map2 = (int*)mmap(0, LEN, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        assert(map != (void*)-1);
        assert(map2 != (void*)-1);
        printf("%ld\n%ld\n\n", (size_t)map, (size_t)map2);
        printf("%p\n%p\n", map, map2);
        assert((size_t)map % 4096 == 0 && "Virtual address is not page aligned!");
        assert((size_t)map2 % 4096 == 0 && "Virtual address is not page aligned!");
        
        for (size_t i = 0; i < LEN / sizeof(int); i++)
        {
            map[i] = i;
            map2[i] = LEN - i;
        }
        
        for (size_t i = 0; i < LEN / sizeof(int); i++)
        {
            assert(map[i] == i);
            assert(map2[i] == LEN - i);
        }

        printf("Done\n");
    }
}