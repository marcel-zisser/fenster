#ifndef SWEB_TIMELORD_H
#define SWEB_TIMELORD_H

#include "types.h"
#include "Scheduler.h"

#define SKIP_RDTSC_MEASUREMENTS (DELAY_USER_THREAD_ROUNDS * 1/4)
#define TAKE_RDTSC_MEASUREMENTS (DELAY_USER_THREAD_ROUNDS * 3/4)

class TimeLord {
public:
  static void switchLords(TimeLord* lord);

  void startOfMeasurement();
  void endOfMeasurement();
  [[nodiscard]] size_t getCurrentCpuTimeUsage() const;

  static void calculateRdtscPerSecondDuringBoot();
  static size_t getCurrentRdtsc();
  static size_t getEndOfSleepRdtsc(size_t usec) ;

  static size_t getBootSchedulingDelay();

private:
  size_t rdtsc_accumulator_ = 0;
  size_t rdtsc_on_schedule_ = 0;

  static size_t rdtsc_increment_per_usec_;
  static uint8 skip_measurements_;
  static uint8 take_measurements_;
  static TimeLord* current_lord_;
};

#endif //SWEB_TIMELORD_H
