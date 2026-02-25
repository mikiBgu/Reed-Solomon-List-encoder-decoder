#ifndef CORRUPTOR_HPP
#define CORRUPTOR_HPP

#include <vector>
#include <random>
#include <algorithm>
#include "gf256.hpp"

class Corruptor
{
private:
    const GF256 &field;
    std::mt19937 gen;

public:
    Corruptor(const GF256 &f) : field(f)
    {
        std::random_device rd;
        gen = std::mt19937(rd());
    }

    // Corrupts exactly 'count' random positions.
    void random_errors(std::vector<uint8_t> &data, int count)
    {
        std::vector<int> indices(data.size());
        std::iota(indices.begin(), indices.end(), 0);
        std::shuffle(indices.begin(), indices.end(), gen);

        std::uniform_int_distribution<> dist(1, 255);
        for (int i = 0; i < count && i < (int)data.size(); ++i)
        {
            data[indices[i]] ^= dist(gen); // Flip bits with XOR
        }
    }
};

#endif