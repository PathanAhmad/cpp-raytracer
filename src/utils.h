#pragma once

#include "vec.h"
#include <random>

inline Vec random_in_unit_disk() {
    static std::mt19937 generator;
    std::uniform_real_distribution<float> distribution(-1.0, 1.0);
    while (true) {
        Vec p(distribution(generator), distribution(generator), 0);
        if (p.length_squared() >= 1) continue;
        return p;
    }
} 