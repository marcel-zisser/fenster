#ifndef SWEB_CLOCK_H
#define SWEB_CLOCK_H

#include "types.h"

class Clock {
public:
  void startOfMeasurement();
  void endOfMeasurement();
  size_t getCurrentCpuTimeUsage() const;

  static void calculateRdtscPerSecondDuringBoot();
  static size_t getCurrentRdtsc();
  static size_t getEndOfSleepRdtsc(size_t seconds) ;

private:
  size_t cpu_time_on_schedule = 0;
  size_t cpu_time_accumulator = 0;

  static size_t rdtsc_increment_per_second_;
};

#endif //SWEB_CLOCK_H
