#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

int main(){
    char *path = "/abcd";
    int fd = shm_open(path, O_RDWR | O_CREAT, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");
    printf("shm_open succeded\n");

    int ok = ftruncate(fd, 4096*100);
    ASSERT_TRUE(ok != -1, "ftruncate failed");
    printf("ftruncate succeded\n");

    ok = shm_unlink(path);
    ASSERT_TRUE(ok != -1, "unlink failed");
    printf("shm_unlink succeded\n");

    fd = shm_open(path, O_RDWR, 0);
    ASSERT_TRUE(fd == -1, "shm_open shouldnt be possible here");
    printf("Reopening a shm_obj without O_CREAT was not possible\n");

    ok = ftruncate(fd, 4096*100);
    ASSERT_TRUE(ok == -1, "ftruncate didn't fail on an invalid fd");
    printf("ftruncate failed successfully (should happen)\n");

    fd = shm_open(path, O_RDWR | O_CREAT, 0);
    ASSERT_TRUE(fd != -1, "Reopening a shm_obj was possible");
    printf("Reopening a shm_obj was possible\n");

    ok = ftruncate(fd, 4096*100);
    ASSERT_TRUE(ok != -1, "ftruncate failed");
    printf("ftruncate succeded\n");

    ok = shm_unlink(path);
    ASSERT_TRUE(ok != -1, "unlink failed");
    printf("shm_unlink succeded\n");
}