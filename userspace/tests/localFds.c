#include "./tests/test-suite.h"
#include "fcntl.h"
#include "wait.h"
#include "string.h"

// The argument flags must include one of the following access
// modes: O_RDONLY, O_WRONLY, or O_RDWR.  These request opening the
// file read-only, write-only, or read/write, respectively.

#define MESSAGE "Hello World!"
#define MESSAGE_SIZE (sizeof(MESSAGE))
#define RET_VAL 17

//---------------------------------------------------------------------------------------------------------------------
#define CREATE_AND_CLOSE_TEST "Create And Close Test"
#define CREATE_AND_CLOSE_FILENAME "/usr/new_file1"
void createAndClose();

//---------------------------------------------------------------------------------------------------------------------
#define CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_TEST "Create Then Open And Close In Loop Test"
#define CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_FILENAME "/usr/new_file2"
#define CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_COUNT 20
void createThenOpenAndCloseInLoop();

//---------------------------------------------------------------------------------------------------------------------
#define CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_TEST "Create Then Open In Loop Then Close Test"
#define CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_FILENAME "/usr/new_file3"
#define CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_COUNT 20
void createThenOpenInLoopThenClose();

//---------------------------------------------------------------------------------------------------------------------
#define DOUBLE_CREATE_TEST "Double Create Test"
#define DOUBLE_CREATE_FILENAME "/usr/new_file4"
void doubleCreate();

//---------------------------------------------------------------------------------------------------------------------
#define DOUBLE_CLOSE_TEST "Double Create Test"
#define DOUBLE_CLOSE_FILENAME "/usr/new_file5"
void doubleClose();

//---------------------------------------------------------------------------------------------------------------------
#define OPEN_AN_INVALID_FILE_TEST "Open An Invalid File Test"
#define OPEN_AN_INVALID_FILE_FILENAME "/usr/new_file6"
void openAnInvalidFile();

//---------------------------------------------------------------------------------------------------------------------
#define WRITING_TO_READ_FILE_TEST "Writing to a read file"
#define WRITING_TO_READ_FILE_FILENAME "/usr/new_file7"
void writingToAReadFile();

//---------------------------------------------------------------------------------------------------------------------
#define READING_FROM_WRITE_FILE_TEST "Reading from write file"
#define READING_FROM_WRITE_FILE_FILENAME "/usr/new_file8"
void readingFromAWriteFile();


//---------------------------------------------------------------------------------------------------------------------
#define PARENT_WRITES_CHILDREN_READ_TEST "Reading from write file"
#define PARENT_WRITES_CHILDREN_READ_FILENAME "/usr/new_file9"
#define PARENT_WRITES_CHILDREN_READ_COUNT 20
void parentWritesChildrenRead();

//---------------------------------------------------------------------------------------------------------------------
#define PARENT_OPENS_CHILD_WRITES_PARENT_READS_TEST "Reading from write file"
#define PARENT_OPENS_CHILD_WRITES_PARENT_READS_FILENAME "/usr/new_file10"
void parentOpensChildWritesParentReads();

//---------------------------------------------------------------------------------------------------------------------
#define PARENT_OPENS_AND_DIES_THEN_CHILD_USES_FD_TEST "Parent Opens And Dies Then Child Uses Fd"
#define PARENT_OPENS_AND_DIES_THEN_CHILD_USES_FD_FILENAME "/usr/new_file11"
void parentOpensAndDiesThenChildUsesFd();



int main() {

// NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
//  createAndClose();
//  createThenOpenAndCloseInLoop();
//  createThenOpenInLoopThenClose();
//  doubleCreate();
//  doubleClose();
//  openAnInvalidFile();
//  writingToAReadFile();
//  readingFromAWriteFile();
//  parentWritesChildrenRead();
//  parentOpensChildWritesParentReads();
  parentOpensAndDiesThenChildUsesFd();
}

void createAndClose() {
  int fd = open(CREATE_AND_CLOSE_FILENAME, O_CREAT | O_RDWR);
  //DEBUG(CREATE_AND_CLOSE_TEST, "fd: %d", fd);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  int ret = close(fd);
  ASSERT_TRUE(ret != -1, "Closing of the file has failed");
}

void createThenOpenAndCloseInLoop() {
  int fd = open(CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_FILENAME, O_CREAT | O_RDWR);
  //DEBUG(CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_COUNT, "fd: %d", fd);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  int ret = close(fd);
  ASSERT_TRUE(ret != -1, "Closing of the file has failed");

  for (int loop = 0; loop < CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_COUNT; ++loop) {
    fd = open(CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_FILENAME, O_RDWR);
    //DEBUG(CREATE_THEN_OPEN_AND_CLOSE_IN_LOOP_TEST, "fd: %d", fd);
    ASSERT_TRUE(fd != -1, "Opening of the file has failed");

    ret = close(fd);
    ASSERT_TRUE(ret != -1, "Closing of the file has failed");
  }
}

void createThenOpenInLoopThenClose() {
  int fd = open(CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_FILENAME, O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");
  int ret = close(fd);
  ASSERT_TRUE(ret != -1, "Closing of the file has failed");

  int fds[CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_COUNT];
  for (int loop = 0; loop < CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_COUNT; ++loop) {
    fds[loop] = open(CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_FILENAME, O_RDWR);
    ASSERT_TRUE(fds[loop] != -1, "Opening of the file has failed");
  }

  for (int loop = 0; loop < CREATE_THEN_OPEN_IN_LOOP_THEN_CLOSE_COUNT; ++loop) {
    ret = close(fds[loop]);
    ASSERT_TRUE(ret != -1, "Closing of the file has failed");
  }
}

void doubleCreate() {
  int fd;

  fd = open(DOUBLE_CREATE_FILENAME, O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "Creating the file has failed");

  fd = open(DOUBLE_CREATE_FILENAME, O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "\"Recreating\" a file should just reopen the file");
}

void doubleClose() {
  int fd = open(DOUBLE_CLOSE_FILENAME, O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  int ret;

  ret = close(fd);
  ASSERT_TRUE(ret != -1, "Closing of the file has failed");

  ret = close(fd);
  ASSERT_TRUE(ret == -1, "Closing a file twice should fail");
}

void openAnInvalidFile() {
  int fd = open(OPEN_AN_INVALID_FILE_FILENAME, O_RDWR);
  ASSERT_TRUE(fd == -1, "File does not exist therefore it shouldn't be possible to open it");
}

void writingToAReadFile() {
  int fd = open(WRITING_TO_READ_FILE_FILENAME, O_CREAT | O_RDONLY);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  ssize_t ret;

  ret = write(fd, MESSAGE, MESSAGE_SIZE);
  ASSERT_TRUE(ret == -1, "Writing to a read only file should not be possible");

  ret = close(fd);
  ASSERT_TRUE(ret != -1, "Closing of the file has failed");
}

void readingFromAWriteFile() {
  int fd = open(READING_FROM_WRITE_FILE_FILENAME, O_CREAT | O_WRONLY);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  ssize_t ret;

  char* buffer[MESSAGE_SIZE];
  ret = read(fd, buffer, MESSAGE_SIZE);
  ASSERT_TRUE(ret == -1, "Reading from a write only file should not be possible");

  ret = close(fd);
  ASSERT_TRUE(ret != -1, "Closing of the file has failed");
}


void parentWritesChildrenRead() {
  int fd = open(PARENT_WRITES_CHILDREN_READ_FILENAME, O_CREAT | O_WRONLY);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  ssize_t ret;
  char send[MESSAGE_SIZE] = MESSAGE;

  ret = write(fd, send, MESSAGE_SIZE);
  ASSERT_TRUE(ret != -1, "Writing to a newly opened file failed");

  // the child will reopen the file so that it starts at offset 0
  ret = close(fd);
  ASSERT_TRUE(ret != -1, "Closing of the file has failed");

  for (int count = 0; count < PARENT_WRITES_CHILDREN_READ_COUNT; ++count) {
    size_t id = fork();
    ASSERT_TRUE(id != -1, "Fork failed");

    if (!id) {
      char receive[MESSAGE_SIZE];
      fd = open(PARENT_WRITES_CHILDREN_READ_FILENAME, O_RDONLY);
      ASSERT_TRUE(fd != -1, "Opening of the file has failed");

      ret = read(fd, receive, MESSAGE_SIZE);
      ASSERT_TRUE(ret == MESSAGE_SIZE, "The child did not read the whole message");
      ASSERT_TRUE(strcmp(receive, send) == 0, "The message that was read is not the same as the one that was sent");
      exit(RET_VAL);
    } else {
      int process_return = 0;

      ret = waitpid(id, &process_return, 0);
      ASSERT_TRUE(ret != -1, "Waitpid failed");
      ASSERT_TRUE(process_return == RET_VAL, "Incorrect status of the waited process");
    }
  }
}

void parentOpensChildWritesParentReads() {
  int fd = open(PARENT_OPENS_CHILD_WRITES_PARENT_READS_FILENAME, O_CREAT | O_WRONLY);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  char send[MESSAGE_SIZE] = MESSAGE;
  char receive[MESSAGE_SIZE];
  ssize_t ret;

  size_t id = fork();
  ASSERT_TRUE(id != -1, "Fork failed");

  if (!id) { // on fork the file should have a new internal fd, so writes of the child shouldn't affect the offset in the parents file
    ret = write(fd, send, MESSAGE_SIZE);
    ASSERT_TRUE(ret != -1, "Writing to the file opened by parent failed");

    ret = close(fd);
    ASSERT_TRUE(ret != -1, "Closing of the file has failed");

    exit(RET_VAL);
  } else {
    int process_return = 0;
    ret = waitpid(id, &process_return, 0);
    ASSERT_TRUE(ret != -1, "Waitpid failed");
    ASSERT_TRUE(process_return == RET_VAL, "Incorrect status of the waited process");

    fd = open(PARENT_OPENS_CHILD_WRITES_PARENT_READS_FILENAME, O_CREAT | O_RDONLY);
    ASSERT_TRUE(fd != -1, "Opening of the file has failed");

    ret = read(fd, receive, MESSAGE_SIZE);
    ASSERT_TRUE(ret == MESSAGE_SIZE, "The child did not read the whole message");
    ASSERT_TRUE(strcmp(receive, send) == 0, "The message that was read is not the same as the one that was sent");
  }
}

void parentOpensAndDiesThenChildUsesFd() {
  int fd = open(PARENT_OPENS_AND_DIES_THEN_CHILD_USES_FD_FILENAME, O_CREAT | O_WRONLY);
  ASSERT_TRUE(fd != -1, "Opening of the file has failed");

  ssize_t ret;

  size_t id = fork();
  ASSERT_TRUE(id != -1, "Fork failed");

  if (!id) { // on fork the file should have a new internal fd, so writes of the child shouldn't affect the offset in the parents file
    usleep(100);
    char send[MESSAGE_SIZE] = MESSAGE;
    char receive[MESSAGE_SIZE];

    ret = write(fd, send, MESSAGE_SIZE);
    ASSERT_TRUE(ret != -1, "Writing to the file opened by parent failed");

    ret = close(fd);
    ASSERT_TRUE(ret != -1, "Closing of the file has failed");

    fd = open(PARENT_OPENS_AND_DIES_THEN_CHILD_USES_FD_FILENAME, O_CREAT | O_RDONLY);
    ASSERT_TRUE(fd != -1, "Opening of the file has failed");

    ret = read(fd, receive, MESSAGE_SIZE);
    ASSERT_TRUE(ret == MESSAGE_SIZE, "Did not read the whole message");
    ASSERT_TRUE(strcmp(receive, send) == 0, "The message that was read is not the same as the one that was sent");

    exit(0);
  } else {
    exit(0);
  }
}