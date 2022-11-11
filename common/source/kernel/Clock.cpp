
#include "Clock.h"
#include "Scheduler.h"
#include "debug.h"

void Clock::startOfMeasurement()
{
  cpu_time_on_schedule = Scheduler::instance()->getCurrentRdtsc();
}

void Clock::endOfMeasurement()
{
  size_t cpu_time_on_deschedule = Scheduler::instance()->getCurrentRdtsc();
  cpu_time_accumulator += cpu_time_on_deschedule - cpu_time_on_schedule;
}

size_t Clock::getCurrentCpuTimeUsage() const
{
  size_t cpu_time_on_request = Scheduler::instance()->getCurrentRdtsc();
  debug(CLOCK, "cpu_time_on_request: %zu", cpu_time_on_request);
  debug(CLOCK, "cpu_time_accumulator: %zu", cpu_time_accumulator);
  debug(CLOCK, "cpu_time_on_schedule: %zu", cpu_time_on_schedule);

  return (cpu_time_accumulator + (cpu_time_on_request - cpu_time_on_schedule)) * 1000000;
}
