#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "wait.h"
#include "sched.h"
#include "fcntl.h"
#include "string.h"
#include "unistd.h"
// #include "errno.h"

void openRDONLY_MapWrite();
void shm_openRDONLY_MapWrite();
void anonymous_withoutMapWrite();
void openWRONLY_andRead();
void protNone();

int main(){
  openRDONLY_MapWrite();
  shm_openRDONLY_MapWrite();
  anonymous_withoutMapWrite();
  protNone();
  // openWRONLY_andRead();

}

void openRDONLY_MapWrite(){
  // opens a file with O_RDONLY
  // tries to map file with PROT_WRITE -> should fail
  // maps file with PROT_READ -> should succeed
  // writes on PROT_READ only mappin and should segfault
  int pid = fork();
  if(!pid){
    // int fd = open("sess.txt", O_RDONLY | O_CREAT, 0666);
    int fd = open("/usr/sess.txt", O_RDONLY | O_CREAT);
    assert(fd != -1);
    // you can't open mmap with prot_write when O_RDONLY is set
    char* map = (char*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    assert(map == (char*)-1);

    char* map2 = (char*)mmap(0, 4096, PROT_READ, MAP_SHARED, fd, 0);
    assert(map2 != (char*)-1);

    printf("%d\n", map2[0]);
    map2[0] = 10;
    assert(0);
  } else {
    int status;
    waitpid(pid, &status, NULL);
    printf("openRDONLY_MapWrite done\nret: %d\n", status);
    assert(status == 666 && "child didn't end with an segfault");
  }
}

void shm_openRDONLY_MapWrite(){
  // creates a shm_obj with O_RDWR, truncates it and closes it
  // opens the shm_obj with O_RDONLY
  // tries to map file with PROT_WRITE -> should fail
  // maps file with PROT_READ -> should succeed
  // writes on PROT_READ only mappin and should segfault

  int pid = fork();
  if(!pid){
    // int fd = open("sess.txt", O_RDONLY | O_CREAT, 0666);
    int fd = shm_open("/usr/sess.txt", O_RDWR | O_CREAT, 0);
    assert(fd != -1);

    assert(ftruncate(fd, 4096) != -1);
    char* map_ok = (char*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    assert(map_ok != (char*)-1);
    map_ok[0] = 10;
    close(fd);

    fd = shm_open("/usr/sess.txt", O_RDONLY | O_CREAT, 0);
    shm_unlink("/usr/sess.txt");

    // you can't open mmap with prot_write when O_RDONLY is set
    char* map = (char*)mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
    assert(map == (char*)-1);

    char* map2 = (char*)mmap(0, 4096, PROT_READ, MAP_SHARED, fd, 0);
    assert(map2 != (char*)-1);

    printf("%d\n", map2[0]);
    assert(map2[0] == 10);
    map2[0] = 10;
    assert(0);
  } else {
    int status;
    waitpid(pid, &status, NULL);
    printf("shm_openRDONLY_MapWrite done\nret: %d\n", status);
    assert(status == 666 && "child didn't end with an segfault");
  }
}

void anonymous_withoutMapWrite(){
  int pid = fork();

  if(!pid){
    // int fd = open("sess.txt", O_RDONLY | O_CREAT, 0666);
    
    char* map = (char*)mmap(0, 4096, PROT_READ, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    assert(map != (char*)-1);
    map[0] = 10;
    assert(0);
  } else {
    int status;
    int ret = waitpid(pid, &status, NULL);
    printf("anonymous without MAP_WRITE done\nret: %d\n", status);
    assert(status == 666 && "child didn't end with an segfault");
  }
}

void openWRONLY_andRead(){
  int pid = fork();

  if(!pid){
    // int fd = open("sess.txt", O_WRONLY | O_CREAT, 0666);
    // TODO: this doesnt work as intended, is there a posix specification for this?
    int fd = open("/usr/sess.txt", O_WRONLY | O_CREAT);
    printf("fd: %d\n", fd);

    char* map = (char*)mmap(0, 4096, PROT_WRITE, MAP_SHARED, fd, 0);
    assert(map == (char*)-1);

    char* map2 = (char*)mmap(0, 4096, PROT_READ, MAP_SHARED, fd, 0);
    assert(map2 != (char*)-1);

    printf("%d\n", map2[0]);
    printf("openWRONLY_andRead done\n");
    map2[0] = 10;
    assert(0);
  } else {
    int status;
    waitpid(pid, &status, NULL);
    printf("ret: %d\n", status);
    assert(status == 666 && "child didn't end with an segfault");
  }
}

void protNone(){
  int pid = fork();
  if(!pid){
    // int fd = open("sess.txt", O_RDONLY | O_CREAT, 0666);
    int fd = open("/usr/sess.txt", O_RDONLY | O_CREAT);
    assert(fd != -1);
    // you can't open mmap with prot_write when O_RDONLY is set
    char* map = (char*)mmap(0, 4096, PROT_NONE, MAP_SHARED, fd, 0);
    printf("%d\n", map[0]);
    assert(0);
  } else {
    int status;
    waitpid(pid, &status, NULL);
    printf("protNone done\nret: %d\n", status);
    assert(status == 666 && "child didn't end with an segfault");
  }
}