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

#define LENGTH (100*4096 + 100)
char check_buffer[LENGTH];
char buffer[LENGTH];

void fillArr(char write_buffer[LENGTH]){
  for(int i = 0; i < LENGTH; i++){
    write_buffer[i] = 'a' + i % ('z' - 'a');
  }
  write_buffer[LENGTH - 1] = 0;
}

int main(){
  fillArr(check_buffer);
  int pid = fork();

  if(!pid){
    int fd = open(PATH, O_RDWR | O_CREAT, 0666);
    printf("child opened %d\n", fd);

    ftruncate(fd, LENGTH);
    printf("child truncated %d -> \n", LENGTH);

    char* map = (char*)mmap (0, LENGTH, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    printf("child mapped to %p\n", map);
    fillArr(map);
    map[LENGTH - 1] = 0;
    printf("child:   %s\n", map);
    munmap(map, LENGTH);

  } else {
    int ret;
    waitpid(pid, &ret, NULL);
    assert(ret == 0 && "wrong exit value\n");

    fillArr(check_buffer);
    check_buffer[LENGTH - 1] = 0;
    int fd = open(PATH, O_RDWR, 0666);
    assert(fd != -1);
    printf("parent opened %d\n", fd);

    ret = read(fd, buffer, LENGTH);
    printf("parent read: %d\n", ret);

    printf("\nlen check: %ld read: %ld\n", strlen(check_buffer), strlen(buffer));
    printf("parent: %s\n", buffer);
    printf("\nstrcmp: %d\n", strcmp(check_buffer, buffer));
    assert(strcmp(check_buffer, buffer) == 0 && "strings do not match");
  }

}