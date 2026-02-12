#ifndef DECODER_HPP
#define DECODER_HPP

#include "gf256.hpp"
#include "sudan_interpolator.hpp"
#include "sudan_root_finder.hpp"
#include "polynomial.hpp" // For re-encoding check
#include <vector>
#include <string>
#include <algorithm>
#include <iostream>

class Decoder
{
private:
    std::vector<uint8_t> codeword;
    const GF256 &field;
    int n, k;
    std::vector<uint8_t> eval_points;

public:
    Decoder(const std::vector<uint8_t> &cw, const GF256 &f, int n_val, int k_val, const std::vector<uint8_t> &pts)
        : codeword(cw), field(f), n(n_val), k(k_val), eval_points(pts) {}

    std::vector<uint8_t> get_best_candidate()
    {
        // Finding Q(X, Y)
        SudanInterpolator interpolator(field);
        auto [monomials, coeffs] = interpolator.interpolate(eval_points, codeword, n, k);

        // Finding each message
        SudanRootFinder finder(field);
        std::vector<std::vector<uint8_t>> candidates = finder.find_roots(monomials, coeffs, k);

        // Minimum Distance Decoding
        std::vector<uint8_t> best_candidate;
        int min_errors = n + 1; // A large starting value

        // If no solution is found, we will return a vector full of zeros
        if (candidates.empty())
            return std::vector<uint8_t>(k, 0);

        for (const auto &candidate : candidates)
        {
            // We will re-encode the candidate to check the distance from the word
            // The candidate is the list of coeff's. We will turn it into a poly' and substitute points
            Polynomial poly(candidate, field);
            int errors = 0;
            for (int i = 0; i < n; ++i)
            {
                uint8_t val = poly.evaluate(eval_points[i]);
                if (val != codeword[i])
                {
                    errors++;
                }
            }

            if (errors < min_errors)
            {
                min_errors = errors;
                best_candidate = candidate;
            }
        }

        // If there is no plausible candidate, we will return the first as default
        if (best_candidate.empty() && !candidates.empty())
            return candidates[0];

        return best_candidate;
    }
};

#endif