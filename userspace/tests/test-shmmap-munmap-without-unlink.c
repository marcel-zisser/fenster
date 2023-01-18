#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"


int main(){
     
     size_t map_size = 4096 * 800;

     int pid = fork();

     if(!pid){
          sleep(1);
          int fd = shm_open("/sess", O_RDWR, 0);
          ASSERT_TRUE(fd != -1, "shm_open failed\n");

          int* map = (int*)mmap(0, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
          ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
          printf("%p\n", map);

          ASSERT_TRUE(map[0] == 5, "map wasn't written right");

          int ok = munmap(map, map_size);
          ASSERT_TRUE(ok != -1, "munmap failed\n");
          exit(0);
     } else {
          int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
          ASSERT_TRUE(fd != -1, "shm_open failed\n");
          printf("fd: %d\n", fd);

          int ok = ftruncate(fd, map_size);
          ASSERT_TRUE(ok == 0, "ftruncate returned an error");

          int* map = (int*)mmap(0, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
          ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
          printf("%p\n", map);

          map[0] = 5;
          ASSERT_TRUE(map[0] == 5, "map wasn't written right");
          sleep(2);

          ASSERT_TRUE(map[0] == 5, "value should still be mapped in process, altough child unlinked and unmapped the shm_obj\n");
          ok = munmap(map, map_size);
          ASSERT_TRUE(ok != -1, "munmap failed\n");

          printf("look at the page count, it should be low\n");

          int fd2 = shm_open("/sess", O_RDWR, 0);
          ASSERT_TRUE(fd2 != -1, "shm_open shouldnt fail");
          printf("you found your shm_obj again, good job\n");
          sleep(1);

          printf("I'm going to unlink the shm_obj now, all pages should be freed then\n");
          ok = shm_unlink("/sess");
          ASSERT_TRUE(ok != -1, "shm_unlink failed");
          printf("awesome\n");
     } 
}

