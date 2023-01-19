#include "sys/mman.h"
#include "stdio.h"
#include "stdlib.h"


int main(){
  char *const arg[] = {NULL};
  fork();
  execv("/usr/shm-aslr-print.sweb", arg);
}