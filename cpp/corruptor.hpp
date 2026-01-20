#ifndef CORRUPTOR_HPP
#define CORRUPTOR_HPP

#include <vector>
#include <random>
#include <algorithm>
#include "gf256.hpp"

class Corruptor {
private:
    const GF256& field;
    std::mt19937 gen;

public:
    Corruptor(const GF256& f) : field(f) {
        std::random_device rd;
        gen = std::mt19937(rd());
    }

    // SCENARIO 1: Random "Shot Noise"
    // Corrupts exactly 'count' random positions.
    void random_errors(std::vector<uint8_t>& data, int count) {
        std::vector<int> indices(data.size());
        std::iota(indices.begin(), indices.end(), 0);
        std::shuffle(indices.begin(), indices.end(), gen);

        std::uniform_int_distribution<> dist(1, 255);
        for (int i = 0; i < count && i < (int)data.size(); ++i) {
            data[indices[i]] ^= dist(gen); // Flip bits with XOR
        }
    }

    // SCENARIO 2: Burst Errors
    // Simulates a scratch on a disk or a long interference spike.
    void burst_error(std::vector<uint8_t>& data, int start_idx, int length) {
        std::uniform_int_distribution<> dist(1, 255);
        for (int i = start_idx; i < start_idx + length && i < (int)data.size(); ++i) {
            data[i] ^= dist(gen);
        }
    }

    // SCENARIO 3: Probability-Based Noise
    // Every byte has a 'rate' percent chance of being flipped.
    void probabilistic_noise(std::vector<uint8_t>& data, double rate) {
        std::uniform_real_distribution<> dist(0.0, 1.0);
        std::uniform_int_distribution<> val_dist(1, 255);
        for (auto& byte : data) {
            if (dist(gen) < rate) {
                byte ^= val_dist(gen);
            }
        }
    }
};

#endif