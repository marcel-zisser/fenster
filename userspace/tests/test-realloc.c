//
// Created by nico on 06.12.22.
//
#include "stdio.h"
#include "stdlib.h"
#include "./tests/test-suite.h"


void testNewSizeFitsInStructure();
void testNewSizeBiggerThanAvailable();
void testNewSizeDiffSmallerThanNode();
void testNewSizeDiffBiggerThanNode();

int main(){
  //testNewSizeBiggerThanAvailable();
  //testNewSizeFitsInStructure();
  //testNewSizeDiffSmallerThanNode();
  testNewSizeDiffBiggerThanNode();
}

void testNewSizeFitsInStructure(){
  char* test1 = malloc(10);
  char* test2 = malloc(10);
  char* test3 = malloc(10);

  for (int i = 0; i < 10; i++){
    test1[i] = 'A';
  }

  printf("%p %p %p\n\n", test1, test2, test3);
  free(test2);
  test1 = realloc(test1, 15);
  printf("New Addr: %p\n", test1);
  ASSERT_TRUE(test1 != 0, "REALLOC FAILED");

  for (int i = 0; i < 10; i++){
    printf("%p: %c\n", &test1[i], test1[i]);
  }
}

void testNewSizeBiggerThanAvailable(){
  char* test1 = malloc(10);
  char* test2 = malloc(10);
  char* test3 = malloc(10);

  for (int i = 0; i < 10; i++){
    test1[i] = 'A';
  }

  printf("%p %p %p\n\n", test1, test2, test3);
  free(test2);
  test1 = realloc(test1, 200);
  printf("New Addr: %p\n", test1);
  ASSERT_TRUE(test1 != 0, "REALLOC FAILED");

  for (int i = 0; i < 10; i++){
    printf("%p: %c\n", &test1[i], test1[i]);
  }
}

void testNewSizeDiffSmallerThanNode(){
  char* test1 = malloc(10);
  char* test2 = malloc(10);
  char* test3 = malloc(10);

  for (int i = 0; i < 10; i++){
    test1[i] = 'A';
  }
  test1 = realloc(test1, 5);
  printf("New Addr: %p\n", test1);
  ASSERT_TRUE(test1 != 0, "REALLOC FAILED");

  for (int i = 0; i < 10; i++){
    printf("%p: %c\n", &test1[i], test1[i]);
  }
}

void testNewSizeDiffBiggerThanNode(){
  char* test1 = malloc(50);
  char* test2 = malloc(10);
  char* test3 = malloc(10);

  for (int i = 0; i < 50; i++){
    test1[i] = 'A';
  }
  test1 = realloc(test1, 10);
  printf("New Addr: %p\n", test1);
  ASSERT_TRUE(test1 != 0, "REALLOC FAILED");

  for (int i = 0; i < 10; i++){
    printf("%p: %c\n", &test1[i], test1[i]);
  }
}