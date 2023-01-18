#include "stdio.h"
#include "sys/mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"
#include "assert.h"
#include "string.h"
#include "wait.h"
// #include "errno.h"

void offset();

int main(){
    int pid = fork();

    if(!pid){
        offset();
        exit(0);
    } else {
        int ret;
        waitpid(pid, &ret, NULL);
        assert(ret == 0 && "test-shmmap-offset returned wrong exit code");
    }
    printf("offset finished successfully\n");
}

void offset(){
    int pid = fork();

   if(!pid){
        sleep(1);
        int fd = shm_open("/sess", O_RDWR, 0666);
     //    printf("%s\n", strerror(errno));
        assert(fd != -1);
        ASSERT_TRUE(fd != -1, "shm_open failed\n");

        int* map = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
        printf("%p\n", map);

        int* map_offset = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 4096);
        ASSERT_TRUE(map_offset != (int*)-1, "mmap returned an error");
        printf("%p\n", map_offset);

        ASSERT_TRUE(map[0] == 5, "map wasn't read right");
        ASSERT_TRUE(map_offset[0] == 10, "map wasn't read right");
        printf("child after waiting: %d\n", map[0]);
        printf("child offset after waiting: %d\n", map_offset[0]);

        int ok = shm_unlink("/sess");
        ASSERT_TRUE(ok != -1, "shm_unlink failed\n");

        ok = munmap(map, 4096);
        ASSERT_TRUE(ok != -1, "munmap failed\n");
        exit(0);
   } else {
        int fd = shm_open("/sess", O_CREAT | O_RDWR, 0666);
        ASSERT_TRUE(fd != -1, "shm_open failed\n");
        printf("fd: %d\n", fd);

        int ok = ftruncate(fd, 4096 * 2);
        ASSERT_TRUE(ok == 0, "ftruncate returned an error");

        int* map = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
        printf("%p\n", map);

        int* map_offset = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 4096);
        ASSERT_TRUE(map_offset != (int*)-1, "mmap returned an error");
        printf("%p\n", map_offset);

        map[0] = 5;
        printf("parent before write: %d\n", map[0]);
        printf("parent offset before write: %d\n", map_offset[0]);
        ASSERT_TRUE(map_offset[0] != 5, "ups\n");
        map_offset[0] = 10;
        printf("parent offset after write: %d\n", map_offset[0]);

        ASSERT_TRUE(map[0] == 5, "map wasn't written right");
        ASSERT_TRUE(map_offset[0] == 10, "map wasn't written right");
        sleep(2);
   } 
}

