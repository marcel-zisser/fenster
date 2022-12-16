//
// Created by nico on 05.12.22.
//
#include "unistd.h"
#include "stdio.h"
#include "./tests/test-suite.h"

#define BASIC_INCREASE "SBKR BASIC INCREASE TEST"
#define BASIS_DECREASE "SBKR BASIC DECREASE TEST"

#define INVALID_INCREASE "SBKR INVALID INCREASE TEST"
#define INVALID_DECREASE "SBKR INVALID DECREASE TEST"

#define OUT_OF_PP "SBKR OUT OF PP"

void basicIncrTest();
void basicDecrTest();
void invalidIncrTest();
void invalidDecrTest();
void outOfPPTest();

int main(){
  //basicIncrTest();
  //invalidIncrTest();
  //invalidDecrTest();
  basicDecrTest();
  //outOfPPTest();
}

void basicIncrTest(){
  DEBUG(BASIC_INCREASE, "Test Starting (should count to 4)");

  ASSERT_TRUE(sbrk(4095) != (void*)-1, "SBRK FAILED");
  int * test = (int*)0x300000000000;
  *test = 1;
  printf("Written Value: %d\n", *test);

  ASSERT_TRUE(sbrk(1) != (void*)-1, "SBRK FAILED");
  ASSERT_TRUE(sbrk(1) != (void*)-1, "SBRK FAILED");
  int * test2 = (int*)0x300000001000;
  *test2 = 2;
  printf("Written Value: %d\n", *test2);

  ASSERT_TRUE(sbrk(4096) != (void*)-1, "SBRK FAILED");
  int * test3 = (int*)0x300000002000;
  *test3 = 3;
  printf("Written Value: %d\n", *test3);

  ASSERT_TRUE(sbrk(4096*8) != (void*)-1, "SBRK FAILED");
  int * test4 = (int*)0x30000000a000;
  *test4 = 4;
  printf("Written Value: %d\n", *test4);
}

void invalidIncrTest(){
  DEBUG(INVALID_INCREASE, "Test Starting");

  ASSERT_TRUE(sbrk(8796093022208) == (void*)-1, "SBRK FAILED");
}

void invalidDecrTest(){
  DEBUG(INVALID_DECREASE, "Test Starting");

  ASSERT_TRUE(sbrk(-1) == (void*)-1, "SBRK FAILED");
}

void basicDecrTest(){
  DEBUG(BASIS_DECREASE, "Test Starting - THIS TEST SHOULD TRIGGER AN LOADER ERROR");

  ASSERT_TRUE(sbrk(4096*4) != (void*)-1, "SBRK FAILED");
  int * test4 = (int*)0x300000003000;
  *test4 = 4;
  printf("Written Value: %d\n", *test4);

  ASSERT_TRUE(sbrk(-4096) != (void*)-1, "SBRK FAILED");
  int * test3 = (int*)0x300000002000;
  *test3 = 3;
  printf("Written Value: %d\n", *test3);

  ASSERT_TRUE(sbrk(-4096) != (void*)-1, "SBRK FAILED");
  int * test2 = (int*)0x300000001000;
  *test2 = 2;
  printf("Written Value: %d\n", *test2);

  ASSERT_TRUE(sbrk(-4096) != (void*)-1, "SBRK FAILED");
  int * test1 = (int*)0x300000000000;
  *test1 = 1;
  printf("Written Value: %d\n", *test1);

  ASSERT_TRUE(sbrk(-4096) != (void*)-1, "SBRK FAILED");

  //THIS SHOULD FAIL
  printf("%d", *test1);
}

void outOfPPTest(){
  DEBUG(OUT_OF_PP, "Test Starting");
  ASSERT_TRUE(sbrk(4096*1000) == (void*)-1, "SBRK FAILED");
}