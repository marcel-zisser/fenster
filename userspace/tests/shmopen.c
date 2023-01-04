#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

#define NUM_STRINGS 1
#define STRING_LEN 10
char strings[NUM_STRINGS][STRING_LEN];



void openSimple();
void openAndUnlinkDeletedAtProcessEnd();
void openAndUnlinkDeletedAtClose();
void openAndUnlinkWithFtruncate();
void openLotsOfObjects();

int main(){
  // openSimple();
  // openAndUnlinkDeletedAtProcessEnd();
  // openAndUnlinkDeletedAtClose();
  openAndUnlinkWithFtruncate();
  // openLotsOfObjects();
}

void openSimple(){
  int fd = shm_open("/abcd", O_RDWR | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed");
  int ok = ftruncate(fd, 4096*100);
  ASSERT_TRUE(ok != -1, "ftruncate failed");
}

void openAndUnlinkDeletedAtProcessEnd(){
  int fd = shm_open("/abcd", O_RDWR | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed");
  printf("shm_open succeded\n");

  int ok = shm_unlink("/abcd");
  ASSERT_TRUE(ok != -1, "unlink failed");
  printf("shm_unlink succeded\n");

  fd = shm_open("/abcd", O_RDWR, 0);
  ASSERT_TRUE(fd == -1, "shm_open shouldnt be possible here");
  printf("Reopening a shm_obj without O_CREAT was not possible\n");

  // fd = shm_open("/abcd", O_RDWR | O_CREAT, 0);
  // ASSERT_TRUE(fd != -1, "Reopening a shm_obj was not possible");
  // printf("Reopening a shm_obj was possible\n");

  printf("shm_obj should be deleted after this message, look in log!\n");
}

void openAndUnlinkDeletedAtClose(){
  int fd = shm_open("/abcd", O_RDWR | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed");
  printf("shm_open succeded\n");

  int ok = shm_unlink("/abcd");
  ASSERT_TRUE(ok != -1, "unlink failed");
  printf("shm_unlink succeded\n");

  close(fd);
  printf("shm_obj should have been deleted now! (after close, but before process ends) look in log!\n");
  sleep(1);
}

void openAndUnlinkWithFtruncate(){
  char *path = "/abcd";
    int fd = shm_open(path, O_RDWR | O_CREAT, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");
    printf("shm_open succeded\n");

    int ok = ftruncate(fd, 4096*100);
    ASSERT_TRUE(ok != -1, "ftruncate failed");
    printf("ftruncate succeded\n");

    sleep(1);

    ok = shm_unlink(path);
    ASSERT_TRUE(ok != -1, "unlink failed");
    printf("shm_unlink succeded\n");

    fd = shm_open(path, O_RDWR, 0);
    ASSERT_TRUE(fd == -1, "shm_open shouldnt be possible here");
    printf("Reopening a shm_obj without O_CREAT was not possible\n");

    ok = ftruncate(fd, 4096*100);
    ASSERT_TRUE(ok == -1, "ftruncate didn't fail on an invalid fd");
    printf("ftruncate failed successfully (should happen)\n");

    fd = shm_open(path, O_RDWR | O_CREAT, 0);
    ASSERT_TRUE(fd != -1, "Reopening a shm_obj was possible");
    printf("Reopening a shm_obj was possible\n");

    ok = ftruncate(fd, 4096*100);
    ASSERT_TRUE(ok != -1, "ftruncate failed");
    printf("ftruncate succeded\n");

    sleep(1);

    ok = shm_unlink(path);
    ASSERT_TRUE(ok != -1, "unlink failed");
    printf("shm_unlink succeded\n");
}

