#include "stdio.h"
#include "unistd.h"
#include "fcntl.h"
#include "string.h"
#include "wait.h"
#include "tests/test-suite.h"

#define MESSAGE "Hello World!"

//-----------------------------------------------------------------------------
#define READ_FROM_LINKED_FILE_TEST "Read From Linked File Test"
#define READ_FROM_LINKED_FILE_TEST_FILENAME_1 "./link1"
#define READ_FROM_LINKED_FILE_TEST_FILENAME_2 "./link2"
void readFromLinkedFile();

//-----------------------------------------------------------------------------
#define PARENT_READS_FROM_FILE_LINKED_IN_CHILD_TEST "Parent Reads From File Test"
#define PARENT_READS_FROM_FILE_LINKED_IN_CHILD_FILENAME_1 "./link3"
#define PARENT_READS_FROM_FILE_LINKED_IN_CHILD_FILENAME_2 "./link4"
void parentReadsFromFileLinkedInChild();

//-----------------------------------------------------------------------------
#define LINK_TWICE_TO_SAME_PATH_TEST "Parent Reads From File Test"
#define LINK_TWICE_TO_SAME_PATH_FILENAME_1 "./link5"
#define LINK_TWICE_TO_SAME_PATH_FILENAME_2 "./link6"
void linkTwiceToSamePath();

//-----------------------------------------------------------------------------
#define QUADRUPLE_LINK_TEST "Quadruple Link Test"
#define QUADRUPLE_LINK_FILENAME_1 "./link7"
#define QUADRUPLE_LINK_FILENAME_2 "./link8"
#define QUADRUPLE_LINK_FILENAME_3 "./link9"
#define QUADRUPLE_LINK_FILENAME_4 "./link10"
void quadrupleLink();


int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  //  readFromLinkedFile();
  //  parentReadsFromFileLinkedInChild();
  //  linkTwiceToSamePath();
  quadrupleLink();
}

void readFromLinkedFile() {
  int original_fd = open(READ_FROM_LINKED_FILE_TEST_FILENAME_1, O_CREAT | O_RDWR);
  ASSERT_TRUE(original_fd != -1, "could not create the file");

  long ret;
  ret = write(original_fd, MESSAGE, sizeof(MESSAGE));
  ASSERT_TRUE(ret != -1, "could not write to file");
  ASSERT_TRUE(ret == sizeof(MESSAGE), "did not write the whole message");

  ret = close(original_fd);
  ASSERT_TRUE(ret != -1, "close failed");

  ret = link(READ_FROM_LINKED_FILE_TEST_FILENAME_1, READ_FROM_LINKED_FILE_TEST_FILENAME_2);
  ASSERT_TRUE(ret != -1, "link failed");

  int linked_fd = open(READ_FROM_LINKED_FILE_TEST_FILENAME_2, O_RDWR);
  ASSERT_TRUE(linked_fd != -1, "could not open the file");

  char message_received[sizeof(MESSAGE)];

  ret = read(linked_fd, message_received, sizeof(MESSAGE));
  ASSERT_TRUE(ret != -1, "read failed");
  ASSERT_TRUE(ret ==  sizeof(MESSAGE), "did not read the whole message");

  printf("read from linked file: %s\n", message_received);
  ASSERT_TRUE(strcmp(MESSAGE, message_received) == 0, "message read from the file does not match he expected message");
}

void parentReadsFromFileLinkedInChild() {
  int original_fd = open(PARENT_READS_FROM_FILE_LINKED_IN_CHILD_FILENAME_1, O_CREAT | O_RDWR);
  ASSERT_TRUE(original_fd != -1, "could not create the file");

  long ret;

  ret = close(original_fd);
  ASSERT_TRUE(ret != -1, "close failed");

  int pid = fork();
  ASSERT_TRUE(pid != -1, "fork failed");

  if (pid == 0) {

    ret = link(PARENT_READS_FROM_FILE_LINKED_IN_CHILD_FILENAME_1, PARENT_READS_FROM_FILE_LINKED_IN_CHILD_FILENAME_2);
    ASSERT_TRUE(ret != -1, "link failed");

    int linked_fd = open(PARENT_READS_FROM_FILE_LINKED_IN_CHILD_FILENAME_1, O_CREAT | O_RDWR);
    ASSERT_TRUE(original_fd != -1, "could not create the file");

    ret = write(linked_fd, MESSAGE, sizeof(MESSAGE));
    ASSERT_TRUE(ret != -1, "could not write to file");
    ASSERT_TRUE(ret == sizeof(MESSAGE), "did not write the whole message");

    ret = close(linked_fd);
    ASSERT_TRUE(ret != -1, "close failed");

    exit(0);
    ASSERT_UNREACHABLE("child already exited, you should not be here");
  }

  int status;
  ret = waitpid(pid, &status, NULL);
  ASSERT_TRUE(ret != -1, "waitpid failed");

  int linked_fd = open(PARENT_READS_FROM_FILE_LINKED_IN_CHILD_FILENAME_2, O_CREAT | O_RDWR);
  ASSERT_TRUE(linked_fd != -1, "could not create the file");

  char message_received[sizeof(MESSAGE)];

  ret = read(linked_fd, message_received, sizeof(MESSAGE));
  ASSERT_TRUE(ret != -1, "read failed");
  ASSERT_TRUE(ret ==  sizeof(MESSAGE), "did not read the whole message");

  printf("message read by parent: %s\n", message_received);
  ASSERT_TRUE(strcmp(MESSAGE, message_received) == 0, "message read from the file does not match he expected message");

  ret = close(linked_fd);
  ASSERT_TRUE(ret != -1, "close failed");
}

void linkTwiceToSamePath() {
  int fd = open(LINK_TWICE_TO_SAME_PATH_FILENAME_1, O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "could not create the file");

  long ret;

  ret = link(LINK_TWICE_TO_SAME_PATH_FILENAME_1, LINK_TWICE_TO_SAME_PATH_FILENAME_2);
  ASSERT_TRUE(ret != -1, "link failed");

  ret = link(LINK_TWICE_TO_SAME_PATH_FILENAME_1, LINK_TWICE_TO_SAME_PATH_FILENAME_2);
  ASSERT_TRUE(ret == -1, "link failed");

  ret = link(LINK_TWICE_TO_SAME_PATH_FILENAME_2, LINK_TWICE_TO_SAME_PATH_FILENAME_1);
  ASSERT_TRUE(ret == -1, "link failed");
}

void quadrupleLink() {
  int fd;

  fd = open(QUADRUPLE_LINK_FILENAME_1, O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "could not create the file");

  long ret;

  ret = write(fd, MESSAGE, sizeof(MESSAGE));
  ASSERT_TRUE(ret != -1, "could not write to file");
  ASSERT_TRUE(ret == sizeof(MESSAGE), "did not write the whole message");

  ret = close(fd);
  ASSERT_TRUE(ret != -1, "close failed");

  ret = link(QUADRUPLE_LINK_FILENAME_1, QUADRUPLE_LINK_FILENAME_2);
  ASSERT_TRUE(ret != -1, "link failed");

  ret = link(QUADRUPLE_LINK_FILENAME_2, QUADRUPLE_LINK_FILENAME_3);
  ASSERT_TRUE(ret != -1, "link failed");

  ret = link(QUADRUPLE_LINK_FILENAME_3, QUADRUPLE_LINK_FILENAME_4);
  ASSERT_TRUE(ret != -1, "link failed");

  fd = open(QUADRUPLE_LINK_FILENAME_4, O_RDWR);
  ASSERT_TRUE(fd != -1, "could not create the file");

  char message_received[sizeof(MESSAGE)];

  ret = read(fd, message_received, sizeof(MESSAGE));
  ASSERT_TRUE(ret != -1, "read failed");
  ASSERT_TRUE(ret ==  sizeof(MESSAGE), "did not read the whole message");

  printf("message read from fourth link: %s\n", message_received);
  ASSERT_TRUE(strcmp(MESSAGE, message_received) == 0, "message read from the file does not match he expected message");
}