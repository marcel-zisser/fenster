
#include "Clock.h"
#include "Scheduler.h"
#include "debug.h"

size_t Clock::rdtsc_increment_per_second_ = 0;

void Clock::startOfMeasurement()
{
  cpu_time_on_schedule = getCurrentRdtsc();
}

void Clock::endOfMeasurement()
{
  size_t cpu_time_on_deschedule = getCurrentRdtsc();
  cpu_time_accumulator += cpu_time_on_deschedule - cpu_time_on_schedule;
}

size_t Clock::getCurrentCpuTimeUsage() const
{
  size_t cpu_time_on_request = getCurrentRdtsc();
  debug(CLOCK, "cpu_time_on_request: %zu", cpu_time_on_request);
  debug(CLOCK, "cpu_time_accumulator: %zu", cpu_time_accumulator);
  debug(CLOCK, "cpu_time_on_schedule: %zu", cpu_time_on_schedule);

  return (cpu_time_accumulator + (cpu_time_on_request - cpu_time_on_schedule));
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

