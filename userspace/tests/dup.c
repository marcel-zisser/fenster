#include "fcntl.h"
#include "unistd.h"
#include "wait.h"
#include "./tests/test-suite.h"

#define MESSAGE_QUICK_DUP_TEST "This will be output to the file named dup\n"
#define MESSAGE_QUICK_DUP_TEST_SIZE sizeof(MESSAGE_QUICK_DUP_TEST)
void quickDupTest();

#define MESSAGE_DUP_WITH_FORK "Child wrote this, child and parent will read it!\n"
#define MESSAGE_DUP_WITH_FORK_SIZE sizeof(MESSAGE_DUP_WITH_FORK)
void dupWithFork();

int main () {

  // quickDupTest();
  dupWithFork();
}

void quickDupTest()
{
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  int copy_desc = dup(file_desc);
  write(copy_desc,MESSAGE_QUICK_DUP_TEST, MESSAGE_QUICK_DUP_TEST_SIZE);

  char buffer1[MESSAGE_QUICK_DUP_TEST_SIZE];
  char buffer2[MESSAGE_QUICK_DUP_TEST_SIZE];

  lseek(copy_desc, 0, SEEK_SET);
  read(copy_desc, buffer1, MESSAGE_QUICK_DUP_TEST_SIZE);
  write(1, buffer1, MESSAGE_QUICK_DUP_TEST_SIZE);

  lseek(file_desc, 0, SEEK_SET);
  read(file_desc, buffer2, MESSAGE_QUICK_DUP_TEST_SIZE);
  write(1, buffer2, MESSAGE_QUICK_DUP_TEST_SIZE);
}

void dupWithFork()
{
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  int id = fork();
  ASSERT_TRUE(id != -1, "Fork failed!");

  if (id == 0)
  {
    int copy_desc = dup(file_desc);
    write(copy_desc,MESSAGE_DUP_WITH_FORK, MESSAGE_DUP_WITH_FORK_SIZE);

    char buffer1[MESSAGE_DUP_WITH_FORK_SIZE];

    lseek(copy_desc, 0, SEEK_SET);
    read(copy_desc, buffer1, MESSAGE_DUP_WITH_FORK_SIZE);
    write(1, buffer1, MESSAGE_DUP_WITH_FORK_SIZE);

    exit(0);
  }
  else
  {
    waitpid(id, NULL, NULL);
    char buffer2[MESSAGE_DUP_WITH_FORK_SIZE];

    lseek(file_desc, 0, SEEK_SET);
    read(file_desc, buffer2, MESSAGE_DUP_WITH_FORK_SIZE);
    write(1, buffer2, MESSAGE_DUP_WITH_FORK_SIZE);
  }

  exit(0);
}