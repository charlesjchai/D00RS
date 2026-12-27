#ifndef GRANDOM_HPP
#define GRANDOM_HPP
#include <random>

extern thread_local std::mt19937 gRandom;

/**
  * @note a AND b are inclusive
  */
#define gRandomInt(a, b) std::uniform_int_distribution<int>{(a), (b)}(gRandom)

#endif
