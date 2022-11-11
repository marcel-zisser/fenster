#ifndef SWEB_CLOCK_H
#define SWEB_CLOCK_H

#include "types.h"

class Clock {
public:
  static void switchClocks(Clock* clock);

  void startOfMeasurement();
  void endOfMeasurement();
  size_t getCurrentCpuTimeUsage() const;

  static void calculateRdtscPerSecondDuringBoot();
  static size_t getCurrentRdtsc();
  static size_t getEndOfSleepRdtsc(size_t seconds) ;

private:
  size_t rdtsc_time_accumulator_ = 0;
  size_t rdtsc_on_schedule_ = 0;

  static size_t rdtsc_increment_per_second_;
  static Clock* current_clock_;
};

#endif //SWEB_CLOCK_H
