//
// Created by nico on 05.12.22.
//
#pragma once

#include "Mutex.h"
#include "debug.h"

class RandomGenerator{
  public:
    static RandomGenerator* getInstance();
    size_t get64BitRandomNumber();

  private:
    RandomGenerator();
    static RandomGenerator* instance_;
    static size_t start_state;
    Mutex rand_mutex_;
};