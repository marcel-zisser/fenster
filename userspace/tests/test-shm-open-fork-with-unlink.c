#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

// Parent: creating shm_obj
// Parent: truncating shm_obj
// Parent: mapping into process space
// Parent: sleep()

// Child:  waiting for parent to create shm_obj
// Child:  map shm_obj into process space
// Child:  unlink shm_obj
// Child:  reading from unlinked shm_obj -> NO segfault
// Child:  unmap
// Child:  reading from unmapped address -> segfault

// Parent: reading from unlinked shm_obj -> NO segfault
// Parent: unmap 
// Parent: reading from unmapped address -> segfault

#define NUM 10

int main(){
  int pid = fork();
  if(!pid){
    sleep(1);
    int fd = shm_open("/abcd", O_RDWR, 0);
    ASSERT_TRUE(fd != -1, "shm_open failed");

    int* map = (int*)mmap(NULL, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(map != (int*)-1, "mmap failed");

    ASSERT_TRUE(map[0] == NUM, "This should be possible");
    printf("child: %d\n", map[0]);

    int unlink = shm_unlink("/abcd");
    ASSERT_TRUE(unlink != -1, "unlink failed");

    ASSERT_TRUE(map[0] == NUM, "shm_obj is unlinked but NOT unmapped, this should be possible");
    printf("child: %d\n", map[0]);

    int unmap = munmap(map, 4096);
    ASSERT_TRUE(unmap != -1, "unmap failed");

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
    
    map[0] = NUM;
    sleep(2);
    ASSERT_TRUE(map[0] == NUM, "This should be possible");
    printf("parent %d\n", map[0]);
    int unmap = munmap(map, 4096);
    ASSERT_TRUE(unmap != -1, "unmap failed");

    printf("Parent: %d\n", map[0]);
    ASSERT_UNREACHABLE("reading from unmapped memory");
  }
}