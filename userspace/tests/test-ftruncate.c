#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"
#include "string.h"
#include "unistd.h"

#define LENGTH_BIG 5000
#define LENGTH_SMALL 10

int main(){
  char* check_str = "Operating Systems";

  int fd = open("/usr/ftruncate1.txt", O_RDWR);
  // int fd = open("/test.txt", O_RDWR);
  ASSERT_TRUE(fd != -1, "opening file failed\n");

  ftruncate(fd, LENGTH_BIG);
  char buffer[LENGTH_BIG];
  memset(buffer, 10, LENGTH_BIG);

  int ret = read(fd, buffer, LENGTH_BIG);
  printf("ret: %d\n\n",ret);
  for(int i = ret; i < LENGTH_BIG; i++){
    printf("%d ", buffer[i]);
    ASSERT_TRUE(buffer[i] == 0, "ups");
  }

  close(fd);
  fd = open("/usr/ftruncate1.txt", O_RDWR);

  check_str[LENGTH_SMALL] = 0;
  memset(buffer, 10, LENGTH_BIG);
  buffer[LENGTH_SMALL] = 0;
  ftruncate(fd, LENGTH_SMALL);
  ret = read(fd, buffer, LENGTH_SMALL + 10);
  printf("ret2: %d\n",ret);

  for(int i = 0; buffer[i] != 0; i++){
    printf("%d ", buffer[i]);
  }
  printf("\n%s == %s\n\n", check_str, buffer);
  ASSERT_TRUE(strcmp(check_str, buffer) == 0, "str was wrong\n");


  close(fd);
  fd = open("/usr/ftruncate1.txt", O_RDWR);

  check_str[LENGTH_SMALL] = 0;
  memset(buffer, 10, LENGTH_BIG);
  ftruncate(fd, LENGTH_SMALL);
  ftruncate(fd, LENGTH_SMALL + 1);
  ret = read(fd, buffer, LENGTH_SMALL + 10);
  printf("ret3: %d\n",ret);

  for(int i = 0; buffer[i] != 0; i++){
    printf("%d ", buffer[i]);
  }
  printf("\n%s == %s\n", check_str, buffer);
  ASSERT_TRUE(strcmp(check_str, buffer) == 0, "str was wrong\n");
}