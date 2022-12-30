#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

#define RESERVE_BYTES (500*4096 + 1)
#define WRITE_INTS 4096 * 5

void checkArgs();
void openTwice();
void openMmap();
void open_mmap_big();
void openAndLeaveForNextProcess();
void forkAndOpen();
void openWithoutFtruncate();
void forkWithUnlink();

int main(){
  // checkArgs();
  // openTwice();
  // openMmap();
  // open_mmap_big();
  // openAndLeaveForNextProcess();
  // forkAndOpen();
  // openWithoutFtruncate();
  forkWithUnlink();
}

void forkWithUnlink(){
  int pid = fork();
  if(!pid){
      sleep(1);
      printf("child\n");
      int fd = shm_open("/abcd", O_RDWR, 0);
      ASSERT_TRUE(fd != -1, "shm_open failed");

      int* map = (int*)mmap(NULL, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
      ASSERT_TRUE(map != (int*)-1, "mmap failed");

      printf("child: %d\n", map[0]);

      int unlink = shm_unlink("/abcd");
      ASSERT_TRUE(unlink != -1, "unlink failed");

      printf("child: %d\n", map[0]);
      int unmap = munmap(map, 4096);
      ASSERT_TRUE(unmap != -1, "unmap failed");

      printf("abc\n");
      printf("child: %d\n", map[0]);
      ASSERT_UNREACHABLE("reading from unmapped memory");

  } else {
      int fd = shm_open("/abcd", O_CREAT | O_RDWR, 0);        
      ASSERT_TRUE(fd != -1, "shm_open failed");

      int truncate = ftruncate(fd, 4096);
      ASSERT_TRUE(truncate != -1, "truncate failed");

      int* map = (int*)mmap(NULL, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
      ASSERT_TRUE(map != (int*)-1, "mmap failed");

      printf("parent\n");
      
      map[0] = 10;
      sleep(2);
      printf("parent %d\n", map[0]);
      assert(map[0] == 10);
      munmap(map, 4096);
  }
}

void openWithoutFtruncate(){
    int fd = shm_open("/abcd", O_CREAT | O_RDWR, 0);
    // ftruncate(fd, 4096);
    int* map = (int*)mmap(NULL, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    map[0] = 10;
    printf("Output: %d\n", map[0]);
}

void forkAndOpen(){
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
    // sleep(2);
  } else {
    sleep(1);
    printf("Parent process started\n");
    int fd = shm_open(path, O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");

    int* map = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(map != (void*)-1, "mmap failed");

    printf("%d should be %d\n", map[0], set_to);
    ASSERT_TRUE(map[0] == set_to, "assigning value failed");
    // while(1);
  }
}

void openAndLeaveForNextProcess(){
  int fd = shm_open("/openAndLeaveForNextProcess", O_CREAT | O_RDWR, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed");
  int ok = ftruncate(fd, 4096);
  ASSERT_TRUE(ok == 0, "ftruncate returned an error");
  int* map = (int*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
  ASSERT_TRUE(map != (void*)-1, "mmap failed");
  map[0] = 10;
  ASSERT_TRUE(map[0] == 10, "assigning value failed");
  printf("now run shmopen2.sweb");
}

void open_mmap_big(){
    int fd = shm_open("/abc", O_CREAT | O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");
    int* map = (int*)mmap(0, RESERVE_BYTES, PROT_WRITE | PROT_READ, MAP_PRIVATE, fd, 0);
    assert(map != (void*)-1);
    assert((size_t)map % 4096 == 0 && "Virtual address is not page aligned!");
    
    for (size_t i = 0; i < WRITE_INTS / sizeof(int); i++)
    {
        map[i] = i;
    }
    
    for (size_t i = 0; i < WRITE_INTS / sizeof(int); i++)
    {
        assert(map[i] == i);
    }

    printf("Done\n");
    shm_unlink("/abc");
    getchar();
    munmap(map, RESERVE_BYTES);
    getchar();
    // shm_unlink("/abc");
}

void openMmap(){
  int fd = shm_open("/sess", O_CREAT | O_RDWR, 0);
  int ok = ftruncate(fd, 4096);
  ASSERT_TRUE(ok == 0, "ftruncate returned an error");

  int* map = (int*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  ASSERT_TRUE(map != (int*)-1, "mmap returned an error");
  map[0] = 5;
  ASSERT_TRUE(map[0] == 5, "map wasn't written right");
  printf("Done\n");
  printf("Going to free memory now\n");

  ok = munmap(map, 4096);
  ASSERT_TRUE(ok != -1, "munmap returned an error");
  ok = shm_unlink("/sess");
  ASSERT_TRUE(ok != -1, "shm_unlink returned an error");
  printf("no memory should be allocated anymore");
}

void openTwice(){
  int fd1 = shm_open("/abc", O_CREAT | O_RDWR, 0);
  printf("1: %d\n", fd1);
  ASSERT_TRUE(fd1 != -1, "shm_open returned an error");
  int fd2 = shm_open("/abc", O_RDWR, 0);
  printf("2: %d\n", fd2);
  ASSERT_TRUE(fd2 != -1, "shm_open wasnt correct");
  ASSERT_TRUE(fd1 != fd2, "Those filedescriptors shouldn't equal");
  getchar();
}

void checkArgs(){
  int fd = shm_open("/abc", O_RDONLY | O_RDWR, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_RDONLY and O_RDWR are both defined");

  fd = shm_open("/abc", 0, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_RDONLY or O_RDWR is missing");

  fd = shm_open("/abc", O_RDWR | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed, this shouldn't fail");

  fd = shm_open("/abc", O_RDONLY | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed, this shouldn't fail");

  fd = shm_open("/abc", O_RDONLY | O_CREAT, 0);
  ASSERT_TRUE(fd != -1, "shm_open failed, this shouldn't fail");

  fd = shm_open("/abc", O_CREAT, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_RDONLY or O_RDWR is missing");

  fd = shm_open("sess", O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, / has to be first char");
  
  char* str_long = "/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
  fd = shm_open(str_long, O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, path is too long");

  char* str_null = NULL;
  fd = shm_open(str_null, O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, str is NULL");

  fd = shm_open("/sess", O_RDONLY | O_TRUNC, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_TRUNC without write permissions");

  int ok = shm_unlink(str_long);
  ASSERT_TRUE(ok == -1, "shm_open failed, path is too long");

  ok = shm_unlink(str_null);
  ASSERT_TRUE(ok == -1, "shm_open failed, str is NULL");

  fd = shm_open("/cfrtzvguhoijp", O_RDONLY, 0);
  ASSERT_TRUE(fd == -1, "shm_open failed, O_CREAT wasn't defined and object doesnt exist");
}