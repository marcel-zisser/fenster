#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"
#include "wait.h"

#define LENGTH 1000 * 4096

int main(){
  int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed\n");
  printf("fd: %d\n", fd);

  int ok = ftruncate(fd, LENGTH);
  ASSERT_TRUE(ok == 0, "ftruncate returned an error");

  char* map = (char*)mmap(0, LENGTH, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  ASSERT_TRUE(map != (char*)-1, "mmap returned an error");
  printf("%p\n", map);

  for (size_t i = 0; i < LENGTH / 4096; i++)
  {
    map[i * 4096] = 10;
  }

  for (size_t i = 0; i < LENGTH / 4096; i++)
  {
    map[i * 4096] = 11;
  }

 // shm_unlink("/sess");
  printf("done \n");   
}
