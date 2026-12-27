#include "gRandom.hpp"

thread_local std::mt19937 gRandom{std::random_device{}()};
