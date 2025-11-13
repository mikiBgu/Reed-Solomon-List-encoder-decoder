from itertools import combinations
from typing import List, Tuple, Union
from constants import MSG_LEN, TOTAL_LEN, EVAL_POINTS
from collections import Counter

def lagrange_interpolation(points: List[Union[int, float]], values: List[Union[int, float]]):
    """
    Constructs the Lagrange interpolation polynomial coefficients (as a list).
    Polynomial is represented as [a0, a1, ..., an], meaning:
        P(x) = a0 + a1*x + a2*x^2 + ...
    """
    n = len(points)
    coeffs = [0.0 for _ in range(n)]

    for i in range(n):
        # Basis polynomial Li(x)
        basis = [1.0]
        denom = 1.0
        xi, yi = points[i], values[i]

        for j in range(n):
            if i == j:
                continue
            xj = points[j]
            denom *= (xi - xj)

            # Multiply current basis by (x - xj)
            basis = [0.0] + basis  # shift (multiply by x)
            for k in range(len(basis)-1):
                basis[k] -= xj * basis[k+1]

        # Normalize and add scaled basis to coeffs
        basis = [b * (yi / denom) for b in basis]
        for k in range(n):
            coeffs[k] += basis[k]

    # Round small numerical errors
    coeffs = [round(c, 6) for c in coeffs]
    return tuple(coeffs)  # tuple so it can be hashed

class Decoder:
    def __init__(self, codeword: List[Union[int, float]]):
        self.codeword = codeword

    def generate_subsets(self) -> List[Tuple[List[int], List[int]]]:
        if len(self.codeword) != len(EVAL_POINTS):
            raise ValueError("Points and words must have the same length.")
        if MSG_LEN > len(self.codeword):
            raise ValueError("Subset length cannot exceed total number of points.")

        result = []
        for indices in combinations(range(len(self.codeword)), MSG_LEN):
            sub_points = [EVAL_POINTS[i] for i in indices]
            sub_words = [self.codeword[i] for i in indices]
            result.append((sub_points, sub_words))
        return result

    def decode(self):
        subsets = self.generate_subsets()
        counter = Counter()

        for points, words in subsets:
            coeffs = lagrange_interpolation(points, words)
            counter[coeffs] += 1

        # Print results sorted by frequency
        for poly, count in counter.most_common():
            print(f"{poly} → {count} times")

        return counter
