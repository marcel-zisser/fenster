#include "stdio.h"
#include "unistd.h"
#include "fcntl.h"
#include "string.h"
#include "tests/test-suite.h"


//-----------------------------------------------------------------------------
#define READ_FROM_LINKED_FILE_TEST "Read From Linked File Test"
#define READ_FROM_LINKED_FILE_TEST_FILENAME_1 "./link1"
#define READ_FROM_LINKED_FILE_TEST_FILENAME_2 "./link2"
#define READ_FROM_LINKED_FILE_TEST_MESSAGE "Hello World!"
void readFromLinkedFile();

int main()
{
  readFromLinkedFile();
}

void readFromLinkedFile() {
  int original_fd = open(READ_FROM_LINKED_FILE_TEST_FILENAME_1, O_CREAT | O_RDWR);
  ASSERT_TRUE(original_fd != -1, "could not create the file");

  long ret;
  ret = write(original_fd, READ_FROM_LINKED_FILE_TEST_MESSAGE, sizeof(READ_FROM_LINKED_FILE_TEST_MESSAGE));
  ASSERT_TRUE(ret != -1, "could not write to file");
  ASSERT_TRUE(ret == sizeof(READ_FROM_LINKED_FILE_TEST_MESSAGE), "did not write the whole message");

  ret = close(original_fd);
  ASSERT_TRUE(ret != -1, "close failed");

  ret = link(READ_FROM_LINKED_FILE_TEST_FILENAME_1, READ_FROM_LINKED_FILE_TEST_FILENAME_2);
  ASSERT_TRUE(ret != -1, "link failed");

  int linked_fd = open(READ_FROM_LINKED_FILE_TEST_FILENAME_2, O_RDWR);
  ASSERT_TRUE(linked_fd != -1, "could not open the file");

  char message_received[sizeof(READ_FROM_LINKED_FILE_TEST_MESSAGE)];

  ret = read(linked_fd, message_received, sizeof(READ_FROM_LINKED_FILE_TEST_MESSAGE));
  ASSERT_TRUE(ret != -1, "read failed");
  ASSERT_TRUE(ret ==  sizeof(READ_FROM_LINKED_FILE_TEST_MESSAGE), "did not read the whole message");

  ASSERT_TRUE(strcmp(READ_FROM_LINKED_FILE_TEST_MESSAGE, message_received) == 0, "message read from the file does not match he expected message");
}