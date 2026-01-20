#ifndef DECODER_HPP
#define DECODER_HPP

#define INTER_LIMIT 5000

#include "gf256.hpp"
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <random>
#include <iostream>
#include <fstream>
#include <numeric>

class Decoder {
private:
    std::vector<uint8_t> codeword;
    const GF256& field;
    int n, k;
    std::vector<uint8_t> eval_points;

    // Helper: GF256 Lagrange Interpolation
    // Returns the coefficients of the polynomial passing through (pts, vals)
    std::vector<uint8_t> gf_lagrange(const std::vector<uint8_t>& pts, const std::vector<uint8_t>& vals) {
        int len = pts.size();
        std::vector<uint8_t> poly_acc(len, 0);

        for (int i = 0; i < len; ++i) {
            std::vector<uint8_t> basis = {1};
            uint8_t denom = 1;

            for (int j = 0; j < len; ++j) {
                if (i == j) continue;
                
                // Construct basis: basis = basis * (x + pts[j])
                std::vector<uint8_t> next_basis(basis.size() + 1, 0);
                for (size_t l = 0; l < basis.size(); ++l) {
                    // x term
                    next_basis[l + 1] = field.add(next_basis[l + 1], basis[l]);
                    // constant term
                    next_basis[l] = field.add(next_basis[l], field.mul(basis[l], pts[j]));
                }
                basis = next_basis;
                denom = field.mul(denom, field.add(pts[i], pts[j]));
            }

            uint8_t scale = field.div(vals[i], denom);
            for (int l = 0; l < len; ++l) {
                poly_acc[l] = field.add(poly_acc[l], field.mul(basis[l], scale));
            }
        }
        return poly_acc;
    }

public:
    Decoder(const std::vector<uint8_t>& cw, const GF256& f, int n_val, int k_val, const std::vector<uint8_t>& pts)
        : codeword(cw), field(f), n(n_val), k(k_val), eval_points(pts) {}
        
    std::vector<uint8_t> get_best_candidate() {
        std::map<std::vector<uint8_t>, int> counter;
        std::random_device rd;
        std::mt19937 g(rd());
        std::vector<int> indices(n);
        std::iota(indices.begin(), indices.end(), 0);

        // Speed: 5000 samples is usually enough for small blocks (N=24)
        for (int i = 0; i < INTER_LIMIT; ++i) {
            std::shuffle(indices.begin(), indices.end(), g);
            std::vector<uint8_t> pts, vals;
            for (int j = 0; j < k; ++j) {
                pts.push_back(eval_points[indices[j]]);
                vals.push_back(codeword[indices[j]]);
            }
            counter[gf_lagrange(pts, vals)]++;
        }

        // Find the entry with the highest count
        auto best = std::max_element(counter.begin(), counter.end(),
            [](const auto& a, const auto& b) { return a.second < b.second; });

        return best->first;
    }
};

#endif