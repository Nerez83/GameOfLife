#pragma once
#include <random>
#include <cstdint>

// for generating a lot of pseudo-random booleans by generating a 64-bit number and using every single one
class RandBool
{
    std::mt19937_64 rng;
    uint64_t buffer = 0;
    int remaining = 0;

public:
    RandBool() : rng(std::random_device{}()) {}

    bool next()
    {
        if (remaining == 0)
        {
            buffer = rng();
            remaining = 64;
        }
        bool result = buffer & 1;
        buffer >>= 1;
        --remaining;
        return result;
    }
};
