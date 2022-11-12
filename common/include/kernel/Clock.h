#ifndef SWEB_CLOCK_H
#define SWEB_CLOCK_H

#include "types.h"
#include "Scheduler.h"

#define SKIP_RDTSC_MEASUREMENTS (DELAY_USER_THREAD_ROUNDS * 1/4)
#define TAKE_RDTSC_MEASUREMENTS (DELAY_USER_THREAD_ROUNDS * 3/4)

class Clock {
public:
  static void switchClocks(Clock* clock);

  void startOfMeasurement();
  void endOfMeasurement();
  [[nodiscard]] size_t getCurrentCpuTimeUsage() const;

  static void calculateRdtscPerSecondDuringBoot();
  static size_t getCurrentRdtsc();
  static size_t getEndOfSleepRdtsc(size_t seconds) ;

  static size_t getBootSchedulingDelay();

private:
  size_t rdtsc_accumulator_ = 0;
  size_t rdtsc_on_schedule_ = 0;

  static size_t rdtsc_increment_per_second_;
  static uint8 skip_measurements_;
  static uint8 take_measurements_;
  static Clock* current_clock_;
};

#endif //SWEB_CLOCK_H
