#ifndef SUDAN_ROOT_FINDER_HPP
#define SUDAN_ROOT_FINDER_HPP

#include "gf256.hpp"
#include "sudan_interpolator.hpp"
#include <vector>
#include <algorithm>

struct SearchState
{
    std::vector<Monomial> mons;
    std::vector<uint8_t> coeffs;
    int k_remaining;
    std::vector<uint8_t> current_poly;
    int limit_x;
    int limit_y;
};

class SudanRootFinder
{
private:
    const GF256 &field;

public:
    SudanRootFinder(const GF256 &f) : field(f) {}

    std::vector<std::vector<uint8_t>> find_roots(
        const std::vector<Monomial> &monomials,
        const std::vector<uint8_t> &coeffs,
        int k)
    {
        std::vector<std::vector<uint8_t>> results;
        std::vector<SearchState> stack;

        // 1. Initial Bound Discovery
        int max_a = 0;
        int max_b = 0;
        for (const auto &m : monomials)
        {
            if (m.deg_x > max_a)
                max_a = m.deg_x;
            if (m.deg_y > max_b)
                max_b = m.deg_y;
        }

        // 2. Initial State Setup
        stack.push_back({monomials,
                         coeffs,
                         k,
                         {},
                         max_a + 1,
                         max_b + 1});

        while (!stack.empty())
        {
            SearchState state = std::move(stack.back());
            stack.pop_back();

            if (state.k_remaining <= 0)
            {
                results.push_back(std::move(state.current_poly));
                continue;
            }

            std::vector<uint8_t> roots = find_univariate_roots(state.mons, state.coeffs);

            for (uint8_t root : roots)
            {
                std::vector<uint8_t> next_poly = state.current_poly;
                next_poly.push_back(root);

                std::vector<Monomial> next_mons;
                std::vector<uint8_t> next_coeffs;

                transform_polynomial(state.mons, state.coeffs, root, next_mons, next_coeffs,
                                     state.limit_x, state.limit_y);

                // Safe limit growth for x: degree(x) + degree(y) - 1
                int next_limit_x = state.limit_x + state.limit_y;

                stack.push_back({std::move(next_mons),
                                 std::move(next_coeffs),
                                 state.k_remaining - 1,
                                 std::move(next_poly),
                                 next_limit_x,
                                 state.limit_y});
            }
        }
        return results;
    }

private:
    std::vector<uint8_t> find_univariate_roots(const std::vector<Monomial> &mons, const std::vector<uint8_t> &coeffs)
    {
        std::vector<uint8_t> poly_y(256, 0);
        int max_deg = 0;
        for (size_t i = 0; i < mons.size(); ++i)
        {
            if (mons[i].deg_x == 0)
            {
                int dy = mons[i].deg_y;
                poly_y[dy] = field.add(poly_y[dy], coeffs[i]);
                if (dy > max_deg)
                    max_deg = dy;
            }
        }

        std::vector<uint8_t> roots;
        for (int val = 0; val < 256; ++val)
        {
            uint8_t y = (uint8_t)val;
            uint8_t res = 0;

            // Horner's Method evaluation: O(degree)
            for (int d = max_deg; d >= 0; --d)
            {
                res = field.add(field.mul(res, y), poly_y[d]);
            }

            if (res == 0)
                roots.push_back(y);
        }
        return roots;
    }

    void transform_polynomial(
        const std::vector<Monomial> &src_mons,
        const std::vector<uint8_t> &src_coeffs,
        uint8_t root,
        std::vector<Monomial> &dst_mons,
        std::vector<uint8_t> &dst_coeffs,
        int limit_x,
        int limit_y)
    {
        std::vector<std::vector<uint8_t>> grid(limit_x, std::vector<uint8_t>(limit_y, 0));

        for (size_t i = 0; i < src_mons.size(); ++i)
        {
            int a = src_mons[i].deg_x;
            int b = src_mons[i].deg_y;
            uint8_t coef = src_coeffs[i];

            for (int j = 0; j <= b; ++j)
            {
                if ((b & j) == j)
                { // Lucas Theorem
                    uint8_t root_pow = field.pow(root, b - j);
                    uint8_t val = field.mul(coef, root_pow);
                    int new_deg_x = a + j - 1;

                    if (new_deg_x >= 0)
                    {
                        grid[new_deg_x][j] = field.add(grid[new_deg_x][j], val);
                    }
                }
            }
        }

        for (int x = 0; x < limit_x; ++x)
        {
            for (int y = 0; y < limit_y; ++y)
            {
                if (grid[x][y] != 0)
                {
                    dst_mons.push_back({x, y});
                    dst_coeffs.push_back(grid[x][y]);
                }
            }
        }
    }
};

#endif