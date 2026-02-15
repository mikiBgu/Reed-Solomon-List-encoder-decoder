#ifndef GF256_HPP
#define GF256_HPP

#include <cstdint>
#include <stdexcept>

class GF256
{
private:
    uint8_t exp[512];
    uint8_t log[256];
    const int prim_poly = 0x11d;

public:
    GF256()
    {
        int x = 1;
        for (int i = 0; i < 255; i++)
        {
            exp[i] = x;
            exp[i + 255] = x;
            log[x] = i;
            x <<= 1;
            if (x & 0x100)
                x ^= prim_poly;
        }
    }

    uint8_t add(uint8_t a, uint8_t b) const { return a ^ b; }

    uint8_t mul(uint8_t a, uint8_t b) const
    {
        if (a == 0 || b == 0)
            return 0;
        return exp[log[a] + log[b]];
    }

    uint8_t div(uint8_t a, uint8_t b) const
    {
        if (b == 0)
            throw std::runtime_error("Division by zero");
        if (a == 0)
            return 0;
        return exp[log[a] + 255 - log[b]];
    }

    uint8_t pow(uint8_t a, int b) const
    {
        if (a == 0) return (b == 0) ? 1 : 0; // 0^0 = 1, 0^n = 0
        if (b == 0) return 1;
        uint32_t exp_idx = (static_cast<uint32_t>(log[a]) * b) % 255;
        return exp[exp_idx];
    }
};

#endif