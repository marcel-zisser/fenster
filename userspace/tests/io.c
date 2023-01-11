#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"

int main(){
  int fd = open("/usr/sess.txt", O_RDWR);
  ASSERT_TRUE(fd != -1, "opening file failed\n");

  char* map = (char*)mmap(0, 5, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  ASSERT_TRUE(map != (char*)-1, "mmap failed\n");
  printf("%p\n", map);

  printf("%s\n", map);
}