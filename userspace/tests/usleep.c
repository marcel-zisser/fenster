//
// Created by nico on 17.11.22.
//

#include <stdio.h>
#include "time.h"

int main() {

  //TESTET WITH PHONE STOPWATCH

  printf("TIMER STARTING 1.5 SECONDS\n");
  usleep(1500);
  printf("TIMER STOPPED: 1.5 SECONDS\n");

  printf("TIMER STARTING 5.5 SECONDS\n");
  usleep(5500);
  printf("TIMER STOPPED: 5.5 SECONDS\n");

  printf("TIMER STARTING 10.5 SECONDS\n");
  usleep(10500);
  printf("TIMER STOPPED: 10.5 SECONDS\n");

  printf("TIMER STARTING 20.5 SECONDS\n");
  usleep(20500);
  printf("TIMER STOPPED: 20.5 SECONDS\n");
}
