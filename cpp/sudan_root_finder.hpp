#ifndef SUDAN_ROOT_FINDER_HPP
#define SUDAN_ROOT_FINDER_HPP

#include "gf256.hpp"
#include "sudan_interpolator.hpp"
#include <vector>
#include <algorithm>
#include <map>

struct SearchState {
    std::vector<Monomial> mons;
    std::vector<uint8_t> coeffs;
    int k_remaining;
    std::vector<uint8_t> current_poly;
    int limit_x; // Pre-calculated max degree of x + 1
    int limit_y; // Pre-calculated max degree of y + 1
};

class SudanRootFinder
{
private:
    const GF256 &field;

public:
    SudanRootFinder(const GF256 &f) : field(f) {}

    // Main entry point: Finds all polynomials f(x) such that Q(x, f(x)) = 0
    std::vector<std::vector<uint8_t>> find_roots(
    const std::vector<Monomial> &monomials,
    const std::vector<uint8_t> &coeffs,
    int k)
    {
        std::vector<std::vector<uint8_t>> results;
        std::vector<SearchState> stack;

    // 1. Determine initial bounds from the interpolated polynomial
        int max_a = 0;
        int max_b = 0;
        for (const auto& m : monomials) {
            if (m.deg_x > max_a) max_a = m.deg_x;
            if (m.deg_y > max_b) max_b = m.deg_y;
        }

        // 2. Push initial state with bounds
        // We add 1 to the max degree to get the size (e.g., degree 2 needs size 3)
        stack.push_back({
            monomials, 
            coeffs, 
            k, 
            {},           // Empty starting polynomial f(x)
            max_a + 1,    // initial limit_x
            max_b + 1     // initial limit_y
        });
        while (!stack.empty()) {
            // Pop the top state
            SearchState state = std::move(stack.back());
            stack.pop_back();

            // Base case: If we collected k coefficients, we found a valid candidate
            if (state.k_remaining <= 0) {
                results.push_back(state.current_poly);
                continue;
            }

            // 1. Find roots of P(y) = Q(0, y)
            std::vector<uint8_t> roots = find_univariate_roots(state.mons, state.coeffs);

            // Branch out for each valid root found
            for (uint8_t root : roots) {
                std::vector<uint8_t> next_poly = state.current_poly;
                next_poly.push_back(root);

                std::vector<Monomial> next_mons;
                std::vector<uint8_t> next_coeffs;

                // Pass the current state's limits to the transformer
                transform_polynomial(state.mons, state.coeffs, root, next_mons, next_coeffs, 
                                    state.limit_x, state.limit_y);

                // Calculate new limits for the next state
                // x_limit grows slightly, y_limit is stable
                int next_limit_x = state.limit_x + state.limit_y; 
                
                stack.push_back({
                    std::move(next_mons), 
                    std::move(next_coeffs), 
                    state.k_remaining - 1, 
                    std::move(next_poly),
                    next_limit_x,
                    state.limit_y
                });
            }
        }

        return results;
    }

private:
    // Finds roots of the univariate polynomial obtained by setting x=0 in Q(x,y)
    std::vector<uint8_t> find_univariate_roots(const std::vector<Monomial> &mons, const std::vector<uint8_t> &coeffs)
    {
        // Extract terms where x^0 (i.e., deg_x == 0) to form P(y)
        std::vector<uint8_t> poly_y(256, 0);
        int max_deg = 0;
        for (size_t i = 0; i < mons.size(); ++i)
        {
            if (mons[i].deg_x == 0)
            {
                int dy = mons[i].deg_y;
                poly_y[dy] = field.add(poly_y[dy], coeffs[i]);
                if (dy > max_deg)
                {
                    max_deg = dy;
                }
            }
        }

        // Perform Chien Search (brute-force check all 256 field elements)
        std::vector<uint8_t> roots;
        for (int val = 0; val < 256; ++val)
        {
            uint8_t y = (uint8_t)val;
            uint8_t res = 0;
            // Evaluate using direct summation (Horner's could be used too)
            for (int d = max_deg; d >= 0; --d)
            {
                if (poly_y[d] != 0)
                {
                    res = field.add(res, field.mul(poly_y[d], field.pow(y, d)));
                }
            }   
            if (res == 0)
            {
                roots.push_back(y);
            }
        }
        return roots;
    }

    // Computes Q_new(x, y) such that Q_new(x, y) * x = Q(x, x*y + root)
    void transform_polynomial(
    const std::vector<Monomial> &src_mons, 
    const std::vector<uint8_t> &src_coeffs,
    uint8_t root, 
    std::vector<Monomial> &dst_mons, 
    std::vector<uint8_t> &dst_coeffs,
    int limit_x, 
    int limit_y)
    {
        // Use the limits provided by the state for the grid size
        std::vector<std::vector<uint8_t>> grid(limit_x, std::vector<uint8_t>(limit_y, 0));

        for (size_t i = 0; i < src_mons.size(); ++i) {
            int a = src_mons[i].deg_x;
            int b = src_mons[i].deg_y;
            uint8_t coef = src_coeffs[i];

            for (int j = 0; j <= b; ++j) {
                // Lucas Theorem check
                if ((b & j) == j) { 
                    uint8_t root_pow = field.pow(root, b - j);
                    uint8_t val = field.mul(coef, root_pow);
                    int new_deg_x = a + j - 1;

                    // Protect against the division by x resulting in negative degree
                    if (new_deg_x >= 0) {
                        grid[new_deg_x][j] = field.add(grid[new_deg_x][j], val);
                    }
                }
            }
        }

        // Collect into flat vectors for the next state
        for (int x = 0; x < limit_x; ++x) {
            for (int y = 0; y < limit_y; ++y) {
                if (grid[x][y] != 0) {
                    dst_mons.push_back({x, y});
                    dst_coeffs.push_back(grid[x][y]);
                }
            }
        }
    }

};
#endif