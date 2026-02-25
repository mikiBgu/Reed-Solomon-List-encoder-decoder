#ifndef DECODER_HPP
#define DECODER_HPP

#include "gf256.hpp"
#include "sudan_interpolator.hpp"
#include "sudan_root_finder.hpp"
#include "polynomial.hpp"
#include <vector>
#include <string>
#include <algorithm>

class Decoder
{
private:
    std::vector<uint8_t> codeword;
    const GF256 &field;
    int n, k;
    std::vector<uint8_t> eval_points;

    // Helper to calculate Hamming distance between a candidate and the codeword
    int calculate_errors(const std::vector<uint8_t> &candidate)
    {
        Polynomial poly(candidate, field);
        int errors = 0;
        for (int i = 0; i < n; ++i)
        {
            if (poly.evaluate(eval_points[i]) != codeword[i])
            {
                errors++;
            }
        }
        return errors;
    }

public:
    Decoder(const std::vector<uint8_t> &cw, const GF256 &f, int n_val, int k_val, const std::vector<uint8_t> &pts)
        : codeword(cw), field(f), n(n_val), k(k_val), eval_points(pts) {}

    // Returns all valid candidate messages found by the Sudan algorithm,
    // sorted by their distance from the received codeword (best first).
    std::vector<std::vector<uint8_t>> get_list()
    {
        SudanInterpolator interpolator(field);
        auto [monomials, coeffs] = interpolator.interpolate(eval_points, codeword, n, k);

        SudanRootFinder finder(field);
        std::vector<std::vector<uint8_t>> candidates = finder.find_roots(monomials, coeffs, k);

        if (candidates.empty())
        {
            return {};
        }

        // Sort candidates based on error count (Minimum Distance Decoding)
        std::sort(candidates.begin(), candidates.end(), [this](const auto &a, const auto &b)
                  { return calculate_errors(a) < calculate_errors(b); });

        return candidates;
    }

    // Returns the 0'th (best) element, or a zero-vector if none found.
    std::vector<uint8_t> get_best_candidate()
    {
        auto list = get_list();

        if (list.empty())
        {
            return std::vector<uint8_t>(k, 0);
        }

        return list[0];
    }
};

#endif