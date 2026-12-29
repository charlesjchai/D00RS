#include "base.hpp"
#include <random>

std::mt19937_64 fullSeedMt64() {
    std::random_device rd;
    std::array<unsigned int, std::mt19937_64::state_size> seed_data;
    std::generate_n(seed_data.data(), seed_data.size(), std::ref(rd));
    std::seed_seq seq(seed_data.begin(), seed_data.end());
    return std::mt19937_64(seq);
}
thread_local std::mt19937_64 gRand = fullSeedMt64();
int randInt(int max) {
    return std::uniform_int_distribution<int>(0, max)(gRand);
}
int randInt(int min, int max) {
    return std::uniform_int_distribution<int>(min, max)(gRand);
}