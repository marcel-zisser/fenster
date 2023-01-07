#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

int main(){
    char *path = "/abcd";
    int fd = shm_open(path, O_RDWR | O_CREAT, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");
    printf("shm_open succeded\n");

    int ok = ftruncate(fd, 4096*10);
    ASSERT_TRUE(ok != -1, "ftruncate failed");
    printf("ftruncate succeded\n");

    ok = ftruncate(fd, 4096*1);
    ASSERT_TRUE(ok != -1, "ftruncate failed");
    printf("ftruncate succeded\n");

    ok = ftruncate(fd, 4096*10);
    ASSERT_TRUE(ok != -1, "ftruncate failed");
    printf("ftruncate succeded\n");

    shm_unlink("/abcd");
}