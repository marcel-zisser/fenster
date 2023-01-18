#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
// #include "./tests/test-suite.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"
#include "string.h"

// #define PATH "test.txt"
#define PATH "/usr/write.txt"

#define LENGTH 50

int main(){
  int pid = fork();

  if(!pid){
    // int fd = open("/usr/sess.txt", O_RDWR);
    int fd = open(PATH, O_RDWR | O_CREAT, 0666);
    printf("child opened %d\n", fd);
    // ASSERT_TRUE(fd != -1, "opening file failed\n");
    ftruncate(fd, LENGTH);
    printf("child truncated %d -> \n", LENGTH);

    char* map = (char*)mmap (0, LENGTH, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    printf("child mapped to %p\n", map);
    memset(map, 'a', LENGTH);
    map[LENGTH - 1] = 0;
    printf("child set: %s\n", map);
    munmap(map, LENGTH);
    printf("child unmapped %p\n\n", map);

  } else {
    sleep(1);
    char check_buffer[LENGTH];
    memset(check_buffer, 'a', LENGTH);
    check_buffer[LENGTH - 1] = 0;
    int fd = open(PATH, O_RDWR, 0666);
    printf("parent opened %d\n", fd);

    char buffer[LENGTH];
    int ret = read(fd, buffer, LENGTH);
    // printf("read: %d\n", ret);
    // for(int i = 0; i < 100; i++){
    //   printf("%d ", buffer[i]);
    // }
    printf("parent: %s\n", buffer);
    
    assert(strcmp(check_buffer, buffer) == 0 && "strings do not match");
    // char* map = (char*)mmap (0, 10, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    // printf("parent mapped to %p\n", map);
    // printf("parent: %s\n", map);
    waitpid(pid, NULL, NULL);
  }

}