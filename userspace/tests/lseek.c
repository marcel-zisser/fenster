#include "fcntl.h"
#include "unistd.h"
#include "string.h"
#include "./tests/test-suite.h"

#define MESSAGE_1 "abcde*12345*fghij*6789"
#define MESSAGE_SIZE_1 (sizeof(MESSAGE_1))
void writeStringReadSubString();

#define MESSAGE_2 "abc"
#define MESSAGE_SIZE_2 (sizeof(MESSAGE_2))
void loopedReadWrite();

// NOTE: LSEEK IS BEING TESTED THROUGHOUT OTHER I/O SYSCALL TESTS

int main() {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  //writeStringReadSubString();
  loopedReadWrite();
}

void writeStringReadSubString()
{
  size_t ret;
  int fd = open("./SeekSomething", O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "Opening of the fd failed");
  char buffer[MESSAGE_SIZE_1];
  char send[MESSAGE_SIZE_1] = MESSAGE_1;

  ret = write(fd, send, MESSAGE_SIZE_1);
  ASSERT_TRUE(ret != -1, "Initial writing to fd failed");
  lseek(fd, 0, SEEK_SET);

  ret = read(fd, buffer, 6);
  ASSERT_TRUE(ret != -1, "First read of the file has failed");
  ret = write(1, buffer, 6);
  ASSERT_TRUE(ret != -1, "First write to the file has failed");
  lseek(fd, 5, SEEK_CUR);
  ret = read(fd, buffer, 12);
  ASSERT_TRUE(ret != -1, "Second read of the file has failed");
  ret = write(1, buffer, 6);
  ASSERT_TRUE(ret != -1, "Second write to the file has failed");
}

void loopedReadWrite() {
  size_t ret;
  int fd = open("./LoopSomething", O_CREAT | O_RDWR);
  ASSERT_TRUE(fd != -1, "Opening of the fd failed");

  char buffer[MESSAGE_SIZE_2];
  char send[MESSAGE_SIZE_2] = MESSAGE_2;

  ret = write(fd, send, MESSAGE_SIZE_2);
  ASSERT_TRUE(ret != -1, "First write to the file has failed");
  lseek(fd, 0, SEEK_SET);
  ret = read(fd, buffer, 3);
  ASSERT_TRUE(ret != -1, "First read of the file has failed");
  ret = write(1, buffer, 3);
  ASSERT_TRUE(ret != -1, "Second write to the file has failed");

  close(fd);

  for (int i = 0; i <= 5; i++) {
    fd = open("./LoopSomething", O_RDWR);
    ASSERT_TRUE(fd != -1, "Opening of the fd failed");
    lseek(fd, 0, SEEK_END);

    ret = write(fd, send, MESSAGE_SIZE_2);
    ASSERT_TRUE(ret != -1, "Looped write to the file has failed");
    lseek(fd, 0, SEEK_SET);
    ret = read(fd, buffer, 3);
    ASSERT_TRUE(ret != -1, "Looped read of the file has failed");
    ret = write(1, buffer, 3);
    ASSERT_TRUE(ret != -1, "Second looped write to the file has failed");
    close(fd);
  }
}