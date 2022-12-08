#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"


#define LEN_WRITE 4096
#define LEN_UNMAP 1000

int main(){
    int* map = (int*)mmap(NULL, LEN_WRITE, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(map != (int*)-1);

    for (size_t i = 0; i < LEN_WRITE / sizeof(int); i++)
    {
        map[i] = i;
    }
    getchar();
    munmap(map, LEN_UNMAP);
    getchar();
}