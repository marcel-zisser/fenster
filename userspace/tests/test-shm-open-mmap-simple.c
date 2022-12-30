#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

int main(){
  int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed");
  
  int ok = ftruncate(fd, 4096);
  ASSERT_TRUE(ok != -1, "ftruncate failed");


  int* map = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
  map[0] = 5;
  ASSERT_TRUE(map[0] == 5, "map wasn't written right");
  printf("Done\n");
  printf("Going to free memory now");

  ok = munmap(map, 4096);
  ASSERT_TRUE(ok != -1, "munmap returned an error");
  ok = shm_unlink("/sess");
  ASSERT_TRUE(ok != -1, "shm_unlink returned an error");
  printf("no memory should be allocated anymore");
}