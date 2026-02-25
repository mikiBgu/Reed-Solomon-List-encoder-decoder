#ifndef GF256_HPP
#define GF256_HPP

#include <cstdint>
#include <stdexcept>

class GF256
{
public:
    uint8_t exp_table[512];
    uint8_t log_table[256];
    const int prim_poly = 0x11d;

    GF256()
    {
        int x = 1;
        for (int i = 0; i < 255; i++)
        {
            exp_table[i] = x;
            exp_table[i + 255] = x;
            log_table[x] = i;
            x <<= 1;
            if (x & 0x100)
                x ^= prim_poly;
        }
        log_table[0] = 0; // Special case for log(0), handled in math functions
    }

    inline uint8_t add(uint8_t a, uint8_t b) const { return a ^ b; }

    inline uint8_t mul(uint8_t a, uint8_t b) const
    {
        if (a == 0 || b == 0)
            return 0;
        return exp_table[log_table[a] + log_table[b]];
    }

    inline uint8_t div(uint8_t a, uint8_t b) const
    {
        if (b == 0)
            throw std::runtime_error("Division by zero");
        if (a == 0)
            return 0;
        return exp_table[log_table[a] + 255 - log_table[b]];
    }

    // New optimized math function for the interpolator
    inline uint8_t log_mul(uint8_t log_a, uint8_t log_b) const
    {
        return exp_table[log_a + log_b];
    }

    uint8_t pow(uint8_t a, int b) const
    {
        if (a == 0)
            return (b == 0) ? 1 : 0;
        if (b == 0)
            return 1;
        return exp_table[(static_cast<uint32_t>(log_table[a]) * b) % 255];
    }
};

#endif