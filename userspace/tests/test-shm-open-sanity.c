#include "stdio.h"
#include "stdlib.h"
#include "fcntl.h"
#include "assert.h"
#include "string.h"
#include "sys/mman.h"
// #include "errno.h"

#define LEN_WORKING 257
#define LEN_NOT_WORKING 258

void shmPathLen();
void shmMultipleSlashes();
void flagCheck();
void shmOpenKernelAddress();

int main(){
  shmPathLen();
  shmMultipleSlashes();
  flagCheck();
  shmOpenKernelAddress();
}

void shmPathLen(){
  printf("shmPathLen\n");
  char buffer[LEN_WORKING];
  memset(buffer, 'a', LEN_WORKING);
  buffer[0] = '/';
  buffer[LEN_WORKING - 1] = 0;
  
  int ret = shm_open(buffer, O_RDWR | O_CREAT, 0666);
  // printf("%s\n", strerror(errno));
  printf("working %d\n", ret);
  assert(ret != -1);

  char buffer2[LEN_NOT_WORKING];
  memset(buffer2, 'a', LEN_NOT_WORKING);
  buffer2[0] = '/';
  buffer2[LEN_NOT_WORKING - 1] = 0;
  
  ret = shm_open(buffer2, O_RDWR | O_CREAT, 0666);
  // printf("%s\n", strerror(errno));
  printf("too long %d\n", ret);
  assert(ret == -1);

  ret = shm_unlink(buffer);
  printf("working %d\n", ret);
  assert(ret != -1);

  ret = shm_unlink(buffer2);
  printf("too long %d\n", ret);
  assert(ret == -1);
}

void shmMultipleSlashes(){
  printf("\nshmMultipleSlashes\n");
  int ret = shm_open("/shm/abc", O_RDWR | O_CREAT, 0666);
  assert(ret == -1);

  ret = shm_unlink("/shm/abc");
  assert(ret == -1);
}

void flagCheck(){
  printf("\nflagCheck\n");
  int ret = shm_open("/shm", O_RDONLY | O_RDWR, 0666);
  printf("assigned both: %d\n", ret);
  assert(ret == -1);

  ret = shm_open("/shmabc", O_CREAT, 0666);
  printf("assigned none: %d\n", ret);
  assert(ret == -1);
}

void shmOpenKernelAddress()
{
  printf("\nshmOpenKernelAddress\n");
  int ret = shm_open((char*)0x8000000000000005, O_RDWR | O_CREAT, 0666);
  assert(ret == -1);

  ret = shm_unlink((char*)0xffffffff801e7200);
  assert(ret == -1);
}