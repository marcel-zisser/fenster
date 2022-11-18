#include <stdio.h>
#include "time.h"
#include "./tests/test-suite.h"
#include "sched.h"

#define CLOCK_BASIC_TEST "BASIC CLOCK TEST WITH SIMPLE LOOP"
#define CLOCK_SLEEP_TEST "CLOCK TEST WITH LOOP AND SLEEP"
#define CLOCK_YIELD_TEST "CLOCK TEST WITH LOOP AND YIELD"
#define CLOCK_INSTRUCTION_TEST "CLOCK TEST WITH INSTRUCTIONS IN LOOP"

#define LOOP_COUNT 10000000ULL


void originalClockTest();
void clockTimerBasic();
void clockTimerWithSleep();
void clockTimerWithYield();
void clockTimerWithInstructions();

int main() {

// NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
//    originalClockTest();
//    clockTimerBasic();
//    clockTimerWithSleep();
//    clockTimerWithYield();
      clockTimerWithInstructions();
}

void originalClockTest(){
  unsigned a, d;

  asm volatile("rdtsc" : "=a" (a), "=d" (d));
  unsigned long timestamp_1 = ((unsigned long)a) | (((unsigned long)d) << 32);
  printf("%ld\n", timestamp_1);

  size_t cpu_time = clock();

  asm volatile("rdtsc" : "=a" (a), "=d" (d));
  unsigned long timestamp_2 = ((unsigned long)a) | (((unsigned long)d) << 32);
  printf("%ld\n", timestamp_2);

  printf("%ld %ld",cpu_time, (timestamp_2 - timestamp_1));
}

void clockTimerBasic(){
  DEBUG(CLOCK_BASIC_TEST, "Starting Test\n")

  clock_t start_t = 0;
  clock_t end_t = 0;
  double total_t = 0;

  start_t = clock();
  printf("Starting the program, start_t value : %u\n", start_t);

  printf("Long taking loop, start_t value : %u\n", start_t);
  for (size_t i = 0; i < LOOP_COUNT; ++i){}

  end_t = clock();
  printf("End of long taking loop, end_t value : %u\n", end_t);

  total_t = (double)(end_t - start_t) / CLOCKS_PER_SEC;
  printf("Total CPU Time: %f\n", total_t  );
  DEBUG(CLOCK_BASIC_TEST, "Test done\n")
}

void clockTimerWithSleep(){
  DEBUG(CLOCK_SLEEP_TEST, "Starting Test\n")

  clock_t start_t = 0;
  clock_t end_t = 0;
  double total_t = 0;

  start_t = clock();
  printf("Starting the program, start_t value : %u\n", start_t);

  printf("Long taking loop, start_t value : %u\n", start_t);
  for (size_t i = 0; i < LOOP_COUNT; ++i){}
  sleep(10);

  end_t = clock();
  printf("End of long taking loop, end_t value : %u\n", end_t);

  total_t = (double)(end_t - start_t) / CLOCKS_PER_SEC;
  printf("Total CPU Time (should be the same without sleep): %f\n", total_t  );
  DEBUG(CLOCK_SLEEP_TEST, "Test done\n")
}

void clockTimerWithInstructions(){
  DEBUG(CLOCK_INSTRUCTION_TEST, "Starting Test\n")

  clock_t start_t = 0;
  clock_t end_t = 0;
  double total_t = 0;

  start_t = clock();
  printf("Starting the program, start_t value : %u\n", start_t);

  printf("Long taking loop, start_t value : %u\n", start_t);
  for (size_t i = 0; i < LOOP_COUNT; ++i){
    size_t test = 100000/28942 * 20 + 29;
  }

  end_t = clock();
  printf("End of long taking loop, end_t value : %u\n", end_t);

  total_t = (double)(end_t - start_t) / CLOCKS_PER_SEC;
  printf("Total CPU Time: %f\n", total_t  );
  DEBUG(CLOCK_INSTRUCTION_TEST, "Test done\n")
}

void clockTimerWithYield(){
  DEBUG(CLOCK_YIELD_TEST, "Starting Test\n")

  clock_t start_t = 0;
  clock_t end_t = 0;
  double total_t = 0;

  start_t = clock();
  printf("Starting the program, start_t value : %u\n", start_t);

  printf("Long taking loop, start_t value : %u\n", start_t);
  for (size_t i = 0; i < LOOP_COUNT; ++i){
    sched_yield();
  }

  end_t = clock();
  printf("End of long taking loop, end_t value : %u\n", end_t);

  total_t = (double)(end_t - start_t) / CLOCKS_PER_SEC;
  printf("Total CPU Time: %f\n", total_t  );

  DEBUG(CLOCK_YIELD_TEST, "Test done\n")
}