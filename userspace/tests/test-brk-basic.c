//
// Created by nico on 06.12.22.
//
#include "unistd.h"
#include "stdio.h"
#include "./tests/test-suite.h"

#define BASIC_INCREASE "BKR BASIC INCREASE TEST"
#define BASIS_DECREASE "BKR BASIC DECREASE TEST"

#define INVALID_INCREASE "BKR INVALID INCREASE TEST"
#define INVALID_DECREASE "BKR INVALID DECREASE TEST"

void basicIncrTest();
void basicDecrTest();
void invalidIncrTest();
void invalidDecrTest();

void* start = (void*)0x300000000000;


int main(){
  invalidIncrTest();
  invalidDecrTest();
  //basicIncrTest();
  basicDecrTest();
}

void basicIncrTest(){
  DEBUG(BASIC_INCREASE, "Test Starting (should count to 4)");

  ASSERT_TRUE(brk(start = start + 4095) == 0, "BRK FAILED");
  int * test = (int*)0x300000000000;
  *test = 1;
  printf("Written Value: %d\n", *test);

  ASSERT_TRUE(brk(start = start + 1) == 0, "BRK FAILED");
  ASSERT_TRUE(brk(start = start + 1) == 0, "BRK FAILED");
  int * test2 = (int*)0x300000001000;
  *test2 = 2;
  printf("Written Value: %d\n", *test2);

  ASSERT_TRUE(brk(start = start + 4096) == 0, "BRK FAILED");
  int * test3 = (int*)0x300000002000;
  *test3 = 3;
  printf("Written Value: %d\n", *test3);

  ASSERT_TRUE(brk(start = start + 4096 * 8) == 0, "BRK FAILED");
  int * test4 = (int*)0x30000000a000;
  *test4 = 4;
  printf("Written Value: %d\n", *test4);
}

void invalidIncrTest(){
  DEBUG(INVALID_INCREASE, "Test Starting");

  ASSERT_TRUE(brk((void*)0x380000000000) == -1, "BRK FAILED");
}

void invalidDecrTest(){
  DEBUG(INVALID_DECREASE, "Test Starting");

  ASSERT_TRUE(brk((void*)0x2fffffffffff) == -1, "BRK FAILED");
}

void basicDecrTest(){
  DEBUG(BASIS_DECREASE, "Test Starting - THIS TEST SHOULD TRIGGER AN LOADER ERROR");

  ASSERT_TRUE(brk(start = start + 4096 * 4) == 0, "BRK FAILED");
  int * test4 = (int*)0x300000003000;
  *test4 = 4;
  printf("Written Value: %d\n", *test4);

  ASSERT_TRUE(brk(start = start - 4096) == 0, "BRK FAILED");
  int * test3 = (int*)0x300000002000;
  *test3 = 3;
  printf("Written Value: %d\n", *test3);

  ASSERT_TRUE(brk(start = start - 4096) == 0, "BRK FAILED");
  int * test2 = (int*)0x300000001000;
  *test2 = 2;
  printf("Written Value: %d\n", *test2);

  ASSERT_TRUE(brk(start = start - 4096) == 0, "BRK FAILED");
  int * test1 = (int*)0x300000000000;
  *test1 = 1;
  printf("Written Value: %d\n", *test1);

  ASSERT_TRUE(brk(start = start - 4096) == 0, "BRK FAILED");

  //THIS SHOULD FAIL
  printf("%d", *test1);
}