//
// Created by nico on 05.12.22.
//
#include "RandomGenerator.h"

RandomGenerator *RandomGenerator::instance_ = nullptr;
size_t RandomGenerator::start_state = 0;

RandomGenerator::RandomGenerator():rand_mutex_("RandomGenerator::rand_mutex_") {

}

RandomGenerator* RandomGenerator::getInstance() {
  if (instance_ == nullptr){
    size_t high = 0, low = 0;
    asm volatile("rdtsc" : "=a" (low), "=d" (high));
    start_state = (low) | (high << 32);
    debug(RANDOM_GEN, "INITIAL START STATE %lu \n", start_state);
    instance_ = new RandomGenerator();
  }
  return instance_;
}

size_t RandomGenerator::get64BitRandomNumber(){
  // from https://www.wikiwand.com/en/Xorshift & https://en.wikipedia.org/wiki/Linear-feedback_shift_register
  rand_mutex_.acquire();
  size_t x = start_state;
  x ^= x << 13;
  x ^= x >> 7;
  x ^= x << 17;
  start_state = x;
  rand_mutex_.release();
  return x;
}