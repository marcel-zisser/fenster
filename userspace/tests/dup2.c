#include "fcntl.h"
#include "unistd.h"
#include "string.h"
#include "wait.h"
#include "./tests/test-suite.h"

#define MESSAGE "Hello World!\n"
#define MESSAGE_SIZE sizeof (MESSAGE)
void quickDup2Test();

#define MESSAGE_CHILD "Hello World from a child\n"
#define MESSAGE_CHILD_SIZE sizeof (MESSAGE_CHILD)
void dup2WithFork();

int main () {

  //quickDup2Test();
  dup2WithFork();
}

void quickDup2Test()
{
  size_t ret;
  int file_desc = open("./dup2", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  dup2(file_desc, 1);

  ret = write(1,MESSAGE, MESSAGE_SIZE);
  ASSERT_TRUE(ret != -1, "First writing to fd failed");

  char buffer1[MESSAGE_SIZE];

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer1, MESSAGE_SIZE);
  ASSERT_TRUE(ret != -1, "First reading of fd failed")

  lseek(file_desc, 0, SEEK_SET);
  printf("Buffer: %s", buffer1);

  char buffer2[22];

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer2, 22);
  ASSERT_TRUE(ret != -1, "First reading of fd failed")

  ASSERT_TRUE(strcmp("Buffer: Hello World!\n", buffer2) == 0, "it is not okay");

  // Stdout is closed, check the terminal for assertion failure! => should not fail
}

void dup2WithFork()
{
  size_t ret;
  int file_desc = open("./dup2", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  int id = fork();
  ASSERT_TRUE(id != -1, "Fork failed!");

  if (id == 0)
  {
    dup2(file_desc, 1);
    ret = write(1,MESSAGE_CHILD, MESSAGE_CHILD_SIZE);
    ASSERT_TRUE(ret != -1, "First writing to fd failed");

    char buffer_child[MESSAGE_CHILD_SIZE];

    lseek(file_desc, 0, SEEK_SET);
    ret = read(file_desc, buffer_child, MESSAGE_CHILD_SIZE);
    ASSERT_TRUE(ret != -1, "First reading of fd failed");

    lseek(file_desc, 0, SEEK_SET);
    printf("Buffer: %s", buffer_child);

    char buffer_child_2[8+MESSAGE_CHILD_SIZE];

    lseek(file_desc, 0, SEEK_SET);
    ret = read(file_desc, buffer_child_2, 8+MESSAGE_CHILD_SIZE);
    ASSERT_TRUE(ret != -1, "First reading of fd failed")

    ASSERT_TRUE(strcmp("Buffer: Hello World from a child\n", buffer_child_2) == 0, "it is not okay");
    // Stdout is closed, check the terminal for assertion failure! => should not fail

    exit(0);
  }
  else
    waitpid(id, NULL, NULL);

  exit(0);
}
