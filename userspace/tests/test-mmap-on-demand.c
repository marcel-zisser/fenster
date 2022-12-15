#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"

#define RESERVE_BYTES (1000*4096 + 1)
#define WRITE_INTS 4096 * 5

int main(){
    for (size_t i = 0; i < 10; i++)
    {
        /* code */
        int* map = (int*)mmap(0, RESERVE_BYTES, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        assert(map != (void*)-1);
        assert((size_t)map % 4096 == 0 && "Virtual address is not page aligned!");
        
        for (size_t i = 0; i < WRITE_INTS / sizeof(int); i++)
        {
            map[i] = i;
        }
        
        for (size_t i = 0; i < WRITE_INTS / sizeof(int); i++)
        {
            assert(map[i] == i);
        }

        printf("Done\n");
    }
}