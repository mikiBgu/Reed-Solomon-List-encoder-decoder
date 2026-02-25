#ifndef SUDAN_INTERPOLATOR_HPP
#define SUDAN_INTERPOLATOR_HPP

#include "gf256.hpp"
#include <vector>
#include <algorithm>

struct Monomial
{
    int deg_x;
    int deg_y;
};

class SudanInterpolator
{
private:
    const GF256 &field;

public:
    SudanInterpolator(const GF256 &f) : field(f) {}

    std::pair<std::vector<Monomial>, std::vector<uint8_t>> interpolate(
        const std::vector<uint8_t> &x_coords,
        const std::vector<uint8_t> &y_coords,
        int n, int k)
    {
        // 1. Strict Monomial Selection to prevent anomalies
        std::vector<Monomial> monomials;
        int target = n + 1;
        for (int D = 0; monomials.size() < (size_t)target; ++D)
        {
            for (int b = 0; b <= n; ++b)
            {
                int a = D - b * (k - 1);
                if (a >= 0)
                {
                    monomials.push_back({a, b});
                    if (monomials.size() == (size_t)target)
                        break;
                }
            }
        }

        int R = n;
        int C = monomials.size();
        std::vector<uint8_t> matrix(R * C, 0);

        // 2. Optimized Matrix Construction using Log Tables
        for (int i = 0; i < R; ++i)
        {
            int lx = (x_coords[i] == 0) ? -1 : field.log_table[x_coords[i]];
            int ly = (y_coords[i] == 0) ? -1 : field.log_table[y_coords[i]];

            for (int j = 0; j < C; ++j)
            {
                if ((lx == -1 && monomials[j].deg_x > 0) || (ly == -1 && monomials[j].deg_y > 0))
                {
                    matrix[i * C + j] = 0;
                }
                else
                {
                    int log_sum = 0;
                    if (lx != -1)
                        log_sum += lx * monomials[j].deg_x;
                    if (ly != -1)
                        log_sum += ly * monomials[j].deg_y;
                    matrix[i * C + j] = field.exp_table[log_sum % 255];
                }
            }
        }

        // 3. Gaussian Elimination on Flat Matrix
        int pivot_row = 0;
        std::vector<int> col_pivot_map(C, -1);
        for (int j = 0; j < C && pivot_row < R; ++j)
        {
            int sel = -1;
            for (int i = pivot_row; i < R; ++i)
            {
                if (matrix[i * C + j] != 0)
                {
                    sel = i;
                    break;
                }
            }
            if (sel == -1)
                continue;

            for (int k_col = j; k_col < C; ++k_col)
                std::swap(matrix[pivot_row * C + k_col], matrix[sel * C + k_col]);

            col_pivot_map[j] = pivot_row;
            uint8_t inv = field.div(1, matrix[pivot_row * C + j]);

            for (int k_col = j; k_col < C; ++k_col)
                matrix[pivot_row * C + k_col] = field.mul(matrix[pivot_row * C + k_col], inv);

            for (int i = 0; i < R; ++i)
            {
                if (i != pivot_row && matrix[i * C + j] != 0)
                {
                    uint8_t factor = matrix[i * C + j];
                    for (int k_col = j; k_col < C; ++k_col)
                        matrix[i * C + k_col] ^= field.mul(factor, matrix[pivot_row * C + k_col]);
                }
            }
            pivot_row++;
        }

        // 4. Extract Minimal Solution
        std::vector<uint8_t> solution(C, 0);
        for (int j = C - 1; j >= 0; --j)
        {
            if (col_pivot_map[j] == -1)
            {
                solution[j] = 1; // Setting the first available free variable to 1
                for (int prev = j - 1; prev >= 0; --prev)
                {
                    if (col_pivot_map[prev] != -1)
                    {
                        int r = col_pivot_map[prev];
                        uint8_t sum = 0;
                        for (int c = prev + 1; c < C; ++c)
                            sum ^= field.mul(matrix[r * C + c], solution[c]);
                        solution[prev] = sum;
                    }
                }
                break;
            }
        }
        return {monomials, solution};
    }
};
#endif