
#include "Clock.h"
#include "Scheduler.h"
#include "debug.h"

size_t Clock::rdtsc_increment_per_second_ = 0;
Clock* Clock::current_clock_ = nullptr;

void Clock::startOfMeasurement()
{
  rdtsc_on_schedule_ = getCurrentRdtsc();
}

void Clock::endOfMeasurement()
{
  size_t cpu_time_on_deschedule = getCurrentRdtsc();
  debug(CLOCK, "%zu  \n", rdtsc_increment_per_second_);
  // MAN page: to get the number of seconds used, divide by CLOCKS_PER_SEC.
  // to get the seconds passed divide by rdtsc_increment_per_second_
  // then multiply by CLOCKS_PER_SEC so that the division mentioned in posix then gives the seconds

  // switch the division and multiplication because the numbers are too close o eachother resulting in 0
  rdtsc_time_accumulator_ += ((cpu_time_on_deschedule - rdtsc_on_schedule_) * 1000000 / rdtsc_increment_per_second_);
}

size_t Clock::getCurrentCpuTimeUsage() const
{
  debug(CLOCK, "getCurrentCpuTimeUsage\n");
  debug(CLOCK, "rdtsc_time_accumulator_: %zu\n", rdtsc_time_accumulator_);
  debug(CLOCK, "rdtsc_on_schedule_: %zu\n", rdtsc_on_schedule_);
  debug(CLOCK, "rdtsc_increment_per_second_: %zu\n", rdtsc_increment_per_second_);


  size_t cpu_time_on_request = getCurrentRdtsc();
  debug(CLOCK, "cpu_time_on_request: %zu\n", cpu_time_on_request);

  return (rdtsc_time_accumulator_ +  ((cpu_time_on_request - rdtsc_on_schedule_) * 1000000 / rdtsc_increment_per_second_ ));
}

void Clock::calculateRdtscPerSecondDuringBoot()
{
  static uint8_t skip_measurements = 5;
  static uint8_t take_measurements = 10;

  if (take_measurements <= 0) { // check first because it will most often fail
    return;
  }

  if (skip_measurements > 0) {
    --skip_measurements;
    return;
  }

  --take_measurements;

  static size_t rdtsc_previous = 0; // note that it will get initialized and set to 0 only the first time the function is called
  size_t rdtsc_current = getCurrentRdtsc();

  if (rdtsc_previous)
  {
    size_t rdtsc_increment_per_second_previous = rdtsc_increment_per_second_;

    size_t rdtsc_difference = rdtsc_current - rdtsc_previous;
    size_t rdtsc_increment_per_second_current = (rdtsc_difference * 182065) / 10000; // we can't do floating point calculations

    rdtsc_increment_per_second_ = (rdtsc_increment_per_second_previous + rdtsc_increment_per_second_current) / 2;
  }

  rdtsc_previous = rdtsc_current;
}

size_t Clock::getEndOfSleepRdtsc(size_t seconds)
{
  return getCurrentRdtsc() + rdtsc_increment_per_second_ * seconds;
}

size_t Clock::getCurrentRdtsc() {
  size_t high = 0, low = 0;
  asm volatile("rdtsc" : "=a" (low), "=d" (high));
  return (low) | (high << 32);
}

void Clock::switchClocks(Clock *clock) {
  if (current_clock_)
    current_clock_->endOfMeasurement();

  current_clock_ = clock;

  if (current_clock_)
    current_clock_->startOfMeasurement();
}

