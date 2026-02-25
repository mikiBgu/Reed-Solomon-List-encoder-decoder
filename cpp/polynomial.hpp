#ifndef POLYNOMIAL_HPP
#define POLYNOMIAL_HPP

#include "gf256.hpp"
#include <vector>
#include <string>

class Polynomial
{
public:
    std::vector<uint8_t> coeffs;
    const GF256 &field;

    Polynomial(const std::vector<uint8_t> &c, const GF256 &f) : coeffs(c), field(f) {}
    

    // Static helper to match Python's from_string
    static Polynomial from_string(const std::string &text, const GF256 &field)
    {
        std::vector<uint8_t> c;
        for (char ch : text)
            c.push_back(static_cast<uint8_t>(ch)); //
        return Polynomial(c, field);
    }

    // Horner's Method for evaluation
    uint8_t evaluate(uint8_t x) const
    {
        uint8_t result = 0;
        for (auto it = coeffs.rbegin(); it != coeffs.rend(); ++it)
        {
            result = field.add(field.mul(result, x), *it); //
        }
        return result;
    }
};

#endif