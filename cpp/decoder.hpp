#ifndef DECODER_HPP
#define DECODER_HPP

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
    const int sampling_limit = 1000000;
    const int block_limit = 5000;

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

    void decode_to_file(const std::string& filename) {
        // Map to store: [Polynomial Coefficients] -> [Frequency Count]
        std::map<std::vector<uint8_t>, int> counter;
        
        std::random_device rd;
        std::mt19937 g(rd());
        std::vector<int> indices(n);
        std::iota(indices.begin(), indices.end(), 0);

        std::cout << "Starting C++ Randomized List Decoding..." << std::endl;

        for (int i = 0; i < block_limit; ++i) {
            std::shuffle(indices.begin(), indices.end(), g);
            
            std::vector<uint8_t> pts_subset, vals_subset;
            for (int j = 0; j < k; ++j) {
                pts_subset.push_back(eval_points[indices[j]]);
                vals_subset.push_back(codeword[indices[j]]);
            }
            
            counter[gf_lagrange(pts_subset, vals_subset)]++;
        }

        // Sort results by confidence (frequency)
        std::vector<std::pair<std::vector<uint8_t>, int>> sorted_results(counter.begin(), counter.end());
        std::sort(sorted_results.begin(), sorted_results.end(), [](auto& a, auto& b) {
            return a.second > b.second;
        });

        // Write top 10 candidates to file
        std::ofstream outfile(filename);
        if (!outfile.is_open()) {
            std::cerr << "Error: Could not open " << filename << " for writing." << std::endl;
            return;
        }

        outfile << "--- DECODER RESULTS (Top Candidates) ---\n";
        for (int i = 0; i < std::min(10, (int)sorted_results.size()); ++i) {
            std::string candidate_msg = "";
            for (uint8_t c : sorted_results[i].first) {
                if (c >= 32 && c <= 126) candidate_msg += (char)c; // Only printable
                else candidate_msg += '?';
            }
            outfile << "Confidence: " << sorted_results[i].second 
                    << " | Message: " << candidate_msg << "\n";
        }
        outfile.close();
        std::cout << "Results saved to: bin/" << filename << std::endl;
    }
    // Inside class Decoder...
    std::vector<uint8_t> get_best_candidate() {
        std::map<std::vector<uint8_t>, int> counter;
        std::random_device rd;
        std::mt19937 g(rd());
        std::vector<int> indices(n);
        std::iota(indices.begin(), indices.end(), 0);

        // Speed: 5000 samples is usually enough for small blocks (N=24)
        for (int i = 0; i < block_limit; ++i) {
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