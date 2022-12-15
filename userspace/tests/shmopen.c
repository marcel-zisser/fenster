#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

void checkArgs();
void openTwice();

int main(){
  // checkArgs();
  openTwice();
}

void openTwice(){
  int fd1 = shm_open("/abc", O_CREAT | O_RDWR, 0);
  printf("1: %d\n", fd1);
  ASSERT_TRUE(fd1 != -1, "shm_open wasnt correct");
  int fd2 = shm_open("/abc", O_RDWR, 0);
  printf("2: %d\n", fd2);
  ASSERT_TRUE(fd2 != -1, "shm_open wasnt correct");
  ASSERT_TRUE(fd1 != fd2, "Those filedescriptors shouldn't equal");
  getchar();
}

void checkArgs(){
  int fd = shm_open("/abc", O_RDONLY | O_RDWR, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_RDONLY and O_RDWR are both defined");

  fd = shm_open("/abc", 0, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_RDONLY or O_RDWR is missing");

  fd = shm_open("/abc", O_RDWR | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed, this shouldn't fail");

  fd = shm_open("/abc", O_RDONLY | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed, this shouldn't fail");

  fd = shm_open("/abc", O_RDONLY | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed, this shouldn't fail");

  fd = shm_open("/abc", O_CREAT, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_RDONLY or O_RDWR is missing");

  fd = shm_open("sess", O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, / has to be first char");
  
  char* str_long = "/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
  fd = shm_open(str_long, O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, path is too long");

  char* str_null = NULL;
  fd = shm_open(str_null, O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, str is NULL");

  fd = shm_open("/sess", O_RDONLY | O_TRUNC, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_TRUNC without write permissions");

  int ok = shm_unlink(str_long);
  ASSERT_TRUE(ok == -1, "shm_open failed, path is too long");

  ok = shm_unlink(str_null);
  ASSERT_TRUE(ok == -1, "shm_open failed, str is NULL");

  fd = shm_open("/cfrtzvguhoijp", O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_CREAT wasn't defined and object doesnt exist");
}