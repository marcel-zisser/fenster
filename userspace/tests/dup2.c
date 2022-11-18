#include "fcntl.h"
#include "unistd.h"
#include "string.h"
#include "./tests/test-suite.h"

void quickDup2Test();

int main () {

  quickDup2Test();
}

void quickDup2Test()
{
  size_t ret;
  int file_desc = open("./dup2", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  dup2(file_desc, 1) ;

  ret = write(1,"Hello World!\n", 14);
  ASSERT_TRUE(ret != -1, "First writing to fd failed");

  char buffer1[14];

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer1, 14);
  ASSERT_TRUE(ret != -1, "First reading of fd failed")

  lseek(file_desc, 0, SEEK_SET);
  printf("Buffer: %s", buffer1);

  char buffer2[22];

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer2, 22);
  ASSERT_TRUE(ret != -1, "First reading of fd failed")

  ASSERT_TRUE(strcmp("Buffer: Hello World!\n", buffer2) == 0, "it is okay");

  // Stdout is closed, check the terminal for assertion failure! => should not fail
}
