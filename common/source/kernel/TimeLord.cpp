
#include "TimeLord.h"
#include "Scheduler.h"
#include "debug.h"
#include "Scheduler.h"

size_t TimeLord::rdtsc_increment_per_usec_ = 0;
TimeLord* TimeLord::current_lord_ = nullptr;

void TimeLord::startOfMeasurement()
{
  rdtsc_on_schedule_ = getCurrentRdtsc();
}

void TimeLord::endOfMeasurement()
{
  size_t cpu_time_on_deschedule = getCurrentRdtsc();
  rdtsc_accumulator_ += cpu_time_on_deschedule - rdtsc_on_schedule_;
}

size_t TimeLord::getCurrentCpuTimeUsage() const
{
  size_t cpu_time_on_request = getCurrentRdtsc();
  return (rdtsc_accumulator_ + (cpu_time_on_request - rdtsc_on_schedule_)) / rdtsc_increment_per_usec_ ;
}

void TimeLord::calculateRdtscPerSecondDuringBoot()
{
  static uint8 skip_measurements = SKIP_RDTSC_MEASUREMENTS;
  static uint8 take_measurements = TAKE_RDTSC_MEASUREMENTS;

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
    size_t rdtsc_increment_per_usec_previous = rdtsc_increment_per_usec_;

    size_t rdtsc_difference = rdtsc_current - rdtsc_previous;
    size_t rdtsc_increment_per_usec_current = rdtsc_difference * 18206500;

    rdtsc_increment_per_usec_ = (rdtsc_increment_per_usec_previous + rdtsc_increment_per_usec_current) / 2;
  }

  rdtsc_previous = rdtsc_current;
}

size_t TimeLord::getEndOfSleepRdtsc(size_t usec)
{
  return getCurrentRdtsc() + rdtsc_increment_per_usec_ * usec;
}

size_t TimeLord::getCurrentRdtsc() {
  size_t high = 0, low = 0;
  asm volatile("rdtsc" : "=a" (low), "=d" (high));
  return (low) | (high << 32);
}

void TimeLord::switchLords(TimeLord *lord) {
  if (current_lord_)
    current_lord_->endOfMeasurement();

  current_lord_ = lord;

  if (current_lord_)
    current_lord_->startOfMeasurement();
}

