#ifndef SUDAN_ROOT_FINDER_HPP
#define SUDAN_ROOT_FINDER_HPP

#include "gf256.hpp"
#include "sudan_interpolator.hpp"
#include <vector>
#include <algorithm>
#include <map>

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
        std::vector<std::vector<uint8_t>> candidates;
        recursive_factorization(monomials, coeffs, k, {}, candidates);
        return candidates;
    }

private:
    void recursive_factorization(
        std::vector<Monomial> mons, std::vector<uint8_t> coeffs,
        int k_remaining, std::vector<uint8_t> current_poly,
        std::vector<std::vector<uint8_t>> &results)
    {
        if (k_remaining <= 0)
        {
            results.push_back(current_poly);
            return;
        }

        std::vector<uint8_t> roots = find_univariate_roots(mons, coeffs);
        for (uint8_t root : roots)
        {
            std::vector<uint8_t> next_poly = current_poly;
            next_poly.push_back(root);
            std::vector<Monomial> next_mons;
            std::vector<uint8_t> next_coeffs;
            transform_polynomial(mons, coeffs, root, next_mons, next_coeffs);
            recursive_factorization(next_mons, next_coeffs, k_remaining - 1, next_poly, results);
        }
    }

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
            for (int d = 0; d <= max_deg; ++d)
            {
                if (poly_y[d] != 0)
                    res = field.add(res, field.mul(poly_y[d], power(y, d)));
            }
            if (res == 0)
                roots.push_back(y);
        }
        return roots;
    }

    void transform_polynomial(const std::vector<Monomial> &src_mons, const std::vector<uint8_t> &src_coeffs,
                              uint8_t root, std::vector<Monomial> &dst_mons, std::vector<uint8_t> &dst_coeffs)
    {
        std::map<std::pair<int, int>, uint8_t> temp_poly;
        for (size_t i = 0; i < src_mons.size(); ++i)
        {
            int a = src_mons[i].deg_x;
            int b = src_mons[i].deg_y;
            uint8_t coef = src_coeffs[i];
            for (int j = 0; j <= b; ++j)
            {
                if ((b & j) == j)
                { // Lucas theorem for nCr % 2
                    uint8_t val = field.mul(coef, power(root, b - j));
                    int new_deg_x = a + j - 1;
                    if (new_deg_x >= 0)
                    {
                        std::pair<int, int> key = {new_deg_x, j};
                        temp_poly[key] = field.add(temp_poly[key], val);
                    }
                }
            }
        }
        for (auto const &[degs, coeff] : temp_poly)
        {
            if (coeff != 0)
            {
                dst_mons.push_back({degs.first, degs.second});
                dst_coeffs.push_back(coeff);
            }
        }
    }

    uint8_t power(uint8_t base, int exp)
    {
        uint8_t res = 1;
        for (int i = 0; i < exp; ++i)
            res = field.mul(res, base);
        return res;
    }
};
#endif