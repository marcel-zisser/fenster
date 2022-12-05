//
// Created by nico on 05.12.22.
//
#include "unistd.h"
#include "stdio.h"

int main(){

  printf("Return Value: %p\n", sbrk(4095));
  int * test = (int*)0x300000000000;
  *test = 1;
  printf("Written Value: %d\n", *test);

  printf("Return Value: %p\n", sbrk(1));
  printf("Return Value: %p\n", sbrk(1));
  int * test2 = (int*)0x300000001000;
  *test2 = 1;
  printf("Written Value: %d\n", *test2);

  printf("Return Value: %p\n", sbrk(4096));
  int * test3 = (int*)0x300000002000;
  *test3 = 1;
  printf("Written Value: %d\n", *test3);

  printf("Return Value: %p\n", sbrk(4096*8));
  int * test4 = (int*)0x30000000a000;
  *test4 = 1;
  printf("Written Value: %d\n", *test4);
  //printf("Return Value: %p", sbrk(-1));
}