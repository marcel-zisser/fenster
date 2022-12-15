#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

int main(){
  int fd1 = shm_open("/abc", O_RDWR | O_CREAT, 0);
  printf("1: %d\n", fd1);
  ASSERT_TRUE(fd1 != -1, "shm_open wasnt correct");
  int fd2 = shm_open("/abc", O_RDWR, 0);
  printf("2: %d\n", fd2);
  ASSERT_TRUE(fd2 != -1, "shm_open wasnt correct");
  ASSERT_TRUE(fd1 != fd2, "Those filedescriptors shouldn't equal");
}