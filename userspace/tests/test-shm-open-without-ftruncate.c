#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

int main(){
    int fd = shm_open("/abcd", O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");
    // ftruncate(fd, 4096);
    int* map = (int*)mmap(NULL, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(map != (int*)-1, "mmap failed");
    map[0] = 10;
    ASSERT_UNREACHABLE("This should not be reachable, mmap can't map on non existent pages");
    return 0;
}