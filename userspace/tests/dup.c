#include "fcntl.h"
#include "unistd.h"
#include "./tests/test-suite.h"

void quickDupTest();

int main () {

  quickDupTest();

}

void quickDupTest()
{
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  int copy_desc = dup(file_desc);
  write(copy_desc,"This will be output to the file named dup.txt\n", 46);

  char buffer1[46];
  char buffer2[46];

  lseek(copy_desc, 0, SEEK_SET);
  read(copy_desc, buffer1, 46);
  write(1, buffer1, 46);

  lseek(file_desc, 0, SEEK_SET);
  read(file_desc, buffer2, 46);
  write(1, buffer2, 46);
}