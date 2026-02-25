#ifndef SUDAN_INTERPOLATOR_HPP
#define SUDAN_INTERPOLATOR_HPP

#include "gf256.hpp"
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

// Represents a term x^deg_x * y^deg_y in the bivariate polynomial Q(x,y)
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

    // Finds the coefficients of a bivariate polynomial Q(x,y) such that Q(xi, yi) = 0
    std::pair<std::vector<Monomial>, std::vector<uint8_t>> interpolate(
        const std::vector<uint8_t> &x_coords,
        const std::vector<uint8_t> &y_coords,
        int n,
        int k)
    {
        // 1. Monomial Selection based on (1, k-1) weighted degree
        // We select enough monomials such that unknowns > constraints (n)
        std::vector<Monomial> monomials;
        int max_y_degree = std::ceil(std::sqrt(2.0 * n / k)) + 1;
        int target_num_monomials = n + 1;

        for (int D = 0; monomials.size() < (size_t)target_num_monomials + 2; ++D)
        {
            for (int b = 0; b <= max_y_degree; ++b)
            {
                // Weighted degree calculation: deg = deg_x + deg_y * (k-1)
                int a = D - b * (k - 1);
                if (a >= 0)
                    monomials.push_back({a, b});
            }
        }
        // Trim to exact size needed (slightly more than n)
        if (monomials.size() > (size_t)target_num_monomials)
            monomials.resize(target_num_monomials);

        int m_cols = monomials.size();
        int m_rows = n;

        // 2. Matrix Construction for the linear system M * c = 0
        // Row i enforces the constraint: sum(coeff_j * x_i^a * y_i^b) = 0
        std::vector<std::vector<uint8_t>> matrix(m_rows, std::vector<uint8_t>(m_cols));

        for (int i = 0; i < m_rows; ++i)
        {
            for (int j = 0; j < m_cols; ++j)
            {
                uint8_t val_x = power(x_coords[i], monomials[j].deg_x);
                uint8_t val_y = power(y_coords[i], monomials[j].deg_y);
                matrix[i][j] = field.mul(val_x, val_y);
            }
        }

        // 3. Gaussian Elimination to find the Null Space (Kernel)
        int pivot_row = 0;
        std::vector<int> col_pivot_map(m_cols, -1);

        for (int j = 0; j < m_cols && pivot_row < m_rows; ++j)
        {
            // Find pivot in current column
            int sel = -1;
            for (int i = pivot_row; i < m_rows; ++i)
            {
                if (matrix[i][j] != 0)
                {
                    sel = i;
                    break;
                }
            }
            if (sel == -1)
                continue; // Column is free (no pivot)

            // Swap rows and normalize pivot
            std::swap(matrix[pivot_row], matrix[sel]);
            col_pivot_map[j] = pivot_row;

            uint8_t inv = field.div(1, matrix[pivot_row][j]);
            for (int k_col = j; k_col < m_cols; ++k_col)
                matrix[pivot_row][k_col] = field.mul(matrix[pivot_row][k_col], inv);

            // Eliminate other rows
            for (int i = 0; i < m_rows; ++i)
            {
                if (i != pivot_row && matrix[i][j] != 0)
                {
                    uint8_t factor = matrix[i][j];
                    for (int k_col = j; k_col < m_cols; ++k_col)
                    {
                        uint8_t term = field.mul(factor, matrix[pivot_row][k_col]);
                        matrix[i][k_col] = field.add(matrix[i][k_col], term);
                    }
                }
            }
            pivot_row++;
        }

        // 4. Back Substitution to extract coefficients
        std::vector<uint8_t> solution(m_cols, 0);

        // Find the last free column (variable) and set it to 1 to ensure non-trivial solution
        int free_col = -1;
        for (int j = m_cols - 1; j >= 0; --j)
        {
            if (col_pivot_map[j] == -1)
            {
                free_col = j;
                break;
            }
        }

        if (free_col != -1)
        {
            solution[free_col] = 1; // Set arbitrary value for free variable

            // Solve for dependent variables
            for (int j = free_col - 1; j >= 0; --j)
            {
                if (col_pivot_map[j] != -1)
                {
                    int row = col_pivot_map[j];
                    uint8_t sum = 0;
                    for (int k_col = j + 1; k_col < m_cols; ++k_col)
                        sum = field.add(sum, field.mul(matrix[row][k_col], solution[k_col]));
                    solution[j] = sum;
                }
            }
        }
        return {monomials, solution};
    }

private:
    uint8_t power(uint8_t base, int exp)
    {
        uint8_t res = 1;
        for (int i = 0; i < exp; ++i)
            res = field.mul(res, base);
        return res;
    }
};
#endif