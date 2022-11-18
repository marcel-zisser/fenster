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

#define MESSAGE_DUP_PARENT_WRITES "Hello, I am the parent\n"
#define MESSAGE_DUP_PARENT_WRITE_SIZE sizeof (MESSAGE_DUP_PARENT_WRITES)
#define MESSAGE_DUP_CHILD_WRITES "Hello, I am a child\n"
#define MESSAGE_DUP_CHILD_WRITES_SIZE sizeof (MESSAGE_DUP_CHILD_WRITES)
void dupForkParentWritesChildOverwrites();
void dupChildWritesAfterParentDies();

#define NUMBER_OF_KIDS 10
#define KID_MESSAGE "Hello, I am one of the kids!\n"
#define KID_MESSAGE_SIZE sizeof (KID_MESSAGE)
void dupChildrenWriteInLoop();

#define MESSAGE_OLD "Hello, I am old!\n"
#define MESSAGE_OLD_SIZE sizeof (MESSAGE_OLD)
#define MESSAGE_NEW "Hello, I am new!\n"
#define MESSAGE_NEW_SIZE sizeof (MESSAGE_NEW)
void dupCloseOldOneWriteInNewOne();

int main () {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  // quickDupTest();
  // dupWithFork();
  // dupForkParentWritesChildOverwrites();
  // dupChildWritesAfterParentDies();
  // dupChildrenWriteInLoop();
  dupCloseOldOneWriteInNewOne();
}

void quickDupTest()
{
  size_t ret;
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  int copy_desc = dup(file_desc);
  ret = write(copy_desc,MESSAGE_QUICK_DUP_TEST, MESSAGE_QUICK_DUP_TEST_SIZE);
  ASSERT_TRUE(ret != -1, "First write has failed");

  char buffer1[MESSAGE_QUICK_DUP_TEST_SIZE];
  char buffer2[MESSAGE_QUICK_DUP_TEST_SIZE];

  lseek(copy_desc, 0, SEEK_SET);
  read(copy_desc, buffer1, MESSAGE_QUICK_DUP_TEST_SIZE);
  ASSERT_TRUE(ret != -1, "First read has failed");
  ret = write(1, buffer1, MESSAGE_QUICK_DUP_TEST_SIZE);
  ASSERT_TRUE(ret != -1, "Second write has failed");

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer2, MESSAGE_QUICK_DUP_TEST_SIZE);
  ASSERT_TRUE(ret != -1, "SEcond read has failed");
  ret = write(1, buffer2, MESSAGE_QUICK_DUP_TEST_SIZE);
  ASSERT_TRUE(ret != -1, "Third write has failed");
}

void dupWithFork()
{
  size_t ret;
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  int id = fork();
  ASSERT_TRUE(id != -1, "Fork failed!");

  if (id == 0)
  {
    int copy_desc = dup(file_desc);
    ret = write(copy_desc,MESSAGE_DUP_WITH_FORK, MESSAGE_DUP_WITH_FORK_SIZE);
    ASSERT_TRUE(ret != -1, "First write has failed");

    char buffer1[MESSAGE_DUP_WITH_FORK_SIZE];

    lseek(copy_desc, 0, SEEK_SET);
    ret = read(copy_desc, buffer1, MESSAGE_DUP_WITH_FORK_SIZE);
    ASSERT_TRUE(ret != -1, "First read has failed");
    ret = write(1, buffer1, MESSAGE_DUP_WITH_FORK_SIZE);
    ASSERT_TRUE(ret != -1, "Second write has failed");

    exit(0);
  }
  else
  {
    waitpid(id, NULL, NULL);
    char buffer2[MESSAGE_DUP_WITH_FORK_SIZE];

    lseek(file_desc, 0, SEEK_SET);
    ret = read(file_desc, buffer2, MESSAGE_DUP_WITH_FORK_SIZE);
    ASSERT_TRUE(ret != -1, "Second read has failed");
    ret = write(1, buffer2, MESSAGE_DUP_WITH_FORK_SIZE);
    ASSERT_TRUE(ret != -1, "Third write has failed");
  }

  exit(0);
}

void dupForkParentWritesChildOverwrites() {

  size_t ret;
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  ret = write(file_desc,MESSAGE_DUP_PARENT_WRITES, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "First write has failed");

  char buffer_parent[MESSAGE_DUP_PARENT_WRITE_SIZE];

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer_parent, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "First read has failed");
  ret = write(1, buffer_parent, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "Second write has failed");
  int id = fork();
  ASSERT_TRUE(id != -1, "Fork failed!");

  if (id == 0)
  {
    int copy_desc = dup(file_desc);
    lseek(copy_desc, 0, SEEK_SET);

    ret = write(copy_desc,MESSAGE_DUP_CHILD_WRITES, MESSAGE_DUP_CHILD_WRITES_SIZE);
    ASSERT_TRUE(ret != -1, "Third write has failed");

    char buffer_child[MESSAGE_DUP_CHILD_WRITES_SIZE];

    lseek(copy_desc, 0, SEEK_SET);
    ret = read(file_desc, buffer_child, MESSAGE_DUP_CHILD_WRITES_SIZE);
    ASSERT_TRUE(ret != -1, "Second read has failed");
    ret = write(1, buffer_child, MESSAGE_DUP_CHILD_WRITES_SIZE);
    ASSERT_TRUE(ret != -1, "Fourth write has failed");

    exit(0);
  }

  else
    waitpid(id, NULL, NULL);

  exit(0);
}


void dupChildWritesAfterParentDies() {

  size_t ret;
  size_t parent_id = getpid();
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  ret = write(file_desc,MESSAGE_DUP_PARENT_WRITES, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "First write has failed");

  char buffer_parent[MESSAGE_DUP_PARENT_WRITE_SIZE];

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer_parent, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "First read has failed");
  ret = write(1, buffer_parent, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "Second write has failed");
  int id = fork();
  ASSERT_TRUE(id != -1, "Fork failed!");

  if (id == 0)
  {
    waitpid((int)parent_id, NULL, NULL);

    int copy_desc = dup(file_desc);
    lseek(copy_desc, 0, SEEK_SET);

    ret = write(copy_desc,MESSAGE_DUP_CHILD_WRITES, MESSAGE_DUP_CHILD_WRITES_SIZE);
    ASSERT_TRUE(ret != -1, "Third write has failed");

    char buffer_child[MESSAGE_DUP_CHILD_WRITES_SIZE];

    lseek(copy_desc, 0, SEEK_SET);
    ret = read(file_desc, buffer_child, MESSAGE_DUP_CHILD_WRITES_SIZE);
    ASSERT_TRUE(ret != -1, "Second read has failed");
    ret = write(1, buffer_child, MESSAGE_DUP_CHILD_WRITES_SIZE);
    ASSERT_TRUE(ret != -1, "Fourth write has failed");

    exit(0);
  }

  exit(0);
}

void dupChildrenWriteInLoop() {

  size_t ret;
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  ret = write(file_desc,MESSAGE_DUP_PARENT_WRITES, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "First write has failed");

  char buffer_parent[MESSAGE_DUP_PARENT_WRITE_SIZE];

  lseek(file_desc, 0, SEEK_SET);
  ret = read(file_desc, buffer_parent, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "First read has failed");
  ret = write(1, buffer_parent, MESSAGE_DUP_PARENT_WRITE_SIZE);
  ASSERT_TRUE(ret != -1, "Second write has failed");

  for (int i = 0; i < NUMBER_OF_KIDS; i++)
  {
    int id = fork();
    ASSERT_TRUE(id != -1, "Fork failed!");

    if (id == 0) {
      int copy_desc = dup(file_desc);
      lseek(copy_desc, 0, SEEK_SET);

      ret = write(copy_desc,KID_MESSAGE, KID_MESSAGE_SIZE);
      ASSERT_TRUE(ret != -1, "Third write has failed");

      char buffer_child[KID_MESSAGE_SIZE];

      lseek(copy_desc, 0, SEEK_SET);
      ret = read(file_desc, buffer_child, KID_MESSAGE_SIZE);
      ASSERT_TRUE(ret != -1, "Second read has failed");
      ret = write(1, buffer_child, KID_MESSAGE_SIZE);
      ASSERT_TRUE(ret != -1, "Fourth write has failed");

      close(copy_desc);
      exit(0);
    }
    else
      waitpid(id, NULL, NULL);

  }
  exit(0);
}

void dupCloseOldOneWriteInNewOne()
{
  size_t ret;
  int file_desc = open("./dup", O_CREAT | O_RDWR);
  ASSERT_TRUE(file_desc != -1, "Opening of the fd failed");

  int copy_desc = dup(file_desc);
  close(file_desc);

  ret = write(file_desc,MESSAGE_OLD, MESSAGE_OLD_SIZE);
  ASSERT_TRUE(ret == -1, "Write should fail since we closed the old fd");

  char buffer[MESSAGE_NEW_SIZE];

  lseek(file_desc, 0, SEEK_SET);
  ret = write(copy_desc, MESSAGE_NEW, MESSAGE_NEW_SIZE);
  ASSERT_TRUE(ret != -1, "Write failed, this is bad");

  ret = read(copy_desc, buffer, MESSAGE_NEW_SIZE);
  ASSERT_TRUE(ret != -1, "First read has failed");
  ret = write(1, buffer, MESSAGE_NEW_SIZE);
  ASSERT_TRUE(ret != -1, "Second write has failed");

  close(copy_desc);
}