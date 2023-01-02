#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

void ftruncateWithoutWritePermissions();
void mmapWithoutWritePermissions();


int main(){
    // ftruncateWithoutWritePermissions();
    printf("\n\n");
    mmapWithoutWritePermissions();
}

void ftruncateWithoutWritePermissions(){
    printf("Test ftruncateWithoutWritePermissions started\n");
    char *path = "/abcd";
    int fd = shm_open(path, O_RDONLY | O_CREAT, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");
    printf("shm_open succeded\n");

    int ok = ftruncate(fd, 4096);
    ASSERT_TRUE(ok == -1, "you shouldnt be allowed to write here");

    ok = shm_unlink(path);
    ASSERT_TRUE(ok != -1, "shm_unlink failed");
}

void mmapWithoutWritePermissions(){
    printf("Test mmapWithoutWritePermissions started\n");

    char *path = "/abcde";

    int pid = fork();

    if(!pid){
        sleep(1);
        printf("Child start\n");
        int fd = shm_open(path, O_RDONLY, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        printf("shm_open succeded\n");

        int* map = (int*)mmap(NULL, 4096, PROT_WRITE, MAP_SHARED, fd, 0);
        ASSERT_TRUE(map == (int*)-1, "PROT_WRITE is defined but shm obj is read only");

        int* map2 = (int*)mmap(NULL, 4096, PROT_READ, MAP_SHARED, fd, 0);
        ASSERT_TRUE(map2 != (int*)-1, "mmap failed");

        ASSERT_TRUE(map2[0] == 10, "reading from read-only sh_obj failed");

    } else {
        int fd = shm_open(path, O_RDWR | O_CREAT, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        printf("shm_open succeded\n");

        int ok = ftruncate(fd, 4096);
        ASSERT_TRUE(ok != -1, "ftruncate failed");
        printf("ftruncate succeded\n");

        int* map = (int*)mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        ASSERT_TRUE(map != (int*)-1, "mmap failed");

        map[0] = 10;
        ASSERT_TRUE(map[0] == 10, "writing map failed");
        printf("Parent done\n");
        sleep(2);
    }
}
