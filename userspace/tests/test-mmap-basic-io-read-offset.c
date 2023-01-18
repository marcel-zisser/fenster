#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"
#include "string.h"

int main(){
  int fd = open("/usr/sess.txt", O_RDWR | O_CREAT);
  assert(fd != -1);
  ftruncate(fd,2*4096);
  char buffer[2 * 4096];
  memset(buffer, 'a', 2 * 4096);
  memset(buffer, 'b', 1 * 4096);
  buffer[2* 4096 -10] = 0;
  lseek(fd, 4096, SEEK_SET);
  write(fd, buffer, strlen(buffer));
  close(fd);

  fd = open("/usr/sess.txt", O_RDWR);
  char* map1 = (char*)mmap(0, 10, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

  char* map = (char*)mmap(0, 10, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 4096);
  assert(map != (char*)-1);
  printf("Map: %p\n", map);
  map[10] = 0;
  printf("%s\n", map);
  assert(strcmp(map, "bbbbbbbbbb") == 0);
}
