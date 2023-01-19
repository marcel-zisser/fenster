#include "stdio.h"
#include "stdlib.h"
#include "sys/mman.h"

int main(){
  printf("SHM ADDRESS: %p\n", mmap(0, 4096, PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
}