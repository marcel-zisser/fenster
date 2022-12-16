#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"


int main(){
  int fd = shm_open("/openAndLeaveForNextProcess", O_RDWR, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed");
  int* map = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  ASSERT_TRUE(map != (int*)-1, "mmap failed");
  printf("%d should be 10\n", map[0]);
  ASSERT_TRUE(map[0] == 10, "wrong value");
}
