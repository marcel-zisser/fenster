#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

int main(){
  char* path = "/forkAndOpen";
  int set_to = 10;
  int id = fork();
  if(!id){
    int fd = shm_open(path, O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");

    int ok = ftruncate(fd, 4096);
    ASSERT_TRUE(ok != -1, "ftruncate failed");

    int* map = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(map != (void*)-1, "mmap failed");
    map[0] = set_to;
    ASSERT_TRUE(map[0] == set_to, "assigning value failed");
    printf("Child process finished\n");
  } else {
    sleep(1);
    printf("Parent process started\n");
    int fd = shm_open(path, O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");
    int* map = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(map != (void*)-1, "mmap failed");
    printf("%d should be %d!\n", map[0], set_to);
    ASSERT_TRUE(map[0] == set_to, "assigning value failed");
  }
}