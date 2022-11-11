#ifndef SWEB_CLOCK_H
#define SWEB_CLOCK_H

#include "types.h"

class Clock {
public:
  void startOfMeasurement();
  void endOfMeasurement();
  size_t getCurrentCpuTimeUsage() const;

private:
  size_t cpu_time_on_schedule = 0;
  size_t cpu_time_accumulator = 0;
};

#endif //SWEB_CLOCK_H
