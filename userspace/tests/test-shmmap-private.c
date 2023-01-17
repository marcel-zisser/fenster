#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"
#include "wait.h"

void private();

int main(){
     int pid = fork();

     if(!pid){
          private();
          exit(0);
     } else {
          int ret;
          waitpid(pid, &ret, NULL);
          assert(ret == 0 && "test-shmmap-private returned wrong exit code");
     }
    printf("private finished successfully\n");
}

void private(){
     int pid = fork();

   if(!pid){
        sleep(1);
        int fd = shm_open("/sess", O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed\n");

        int* map = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
        ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
        printf("%p\n", map);

        printf("child before write: %d\n", map[0]);

        ASSERT_TRUE(map[0] == 5, "map wasn't read right in private mapping");
        map[0] = 10;
        printf("child after write: %d\n", map[0]);

        int ok = shm_unlink("/sess");
        ASSERT_TRUE(ok != -1, "shm_unlink failed\n");

        ASSERT_TRUE(map[0] == 10, "map wasn't written right");

        ok = munmap(map, 4096);
        ASSERT_TRUE(ok != -1, "munmap failed\n");
   } else {
        int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed\n");
        printf("fd: %d\n", fd);

        int ok = ftruncate(fd, 4096);
        ASSERT_TRUE(ok == 0, "ftruncate returned an error");

        int* map = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
        printf("%p\n", map);

        map[0] = 5;
        printf("parent before write: %d\n", map[0]);

        ASSERT_TRUE(map[0] == 5, "map wasn't written right");
        sleep(2);

        printf("parent after write: %d\n", map[0]);
        ASSERT_TRUE(map[0] == 5, "value shouldn't be overwritten by a private mapping\n");
        ok = munmap(map, 4096);
        ASSERT_TRUE(ok != -1, "munmap failed\n");
   } 
}

