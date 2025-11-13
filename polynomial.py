from typing import List, Union, Iterable


class Polynomial:
    """A class to represent polynomials with arbitrary coefficients.

    Attributes:
        coeffs (List[Union[int, float]]): Coefficients ordered from lowest degree to highest.
            For example, [1, 2, 3] represents 1 + 2x + 3x².
    """

    def __init__(self, coeffs: List[Union[int, float]]):
        if not coeffs:
            raise ValueError("Coefficient list cannot be empty.")
        if not all(isinstance(c, (int, float)) for c in coeffs):
            raise TypeError("All coefficients must be int or float.")
        # Strip trailing zeros for canonical form
        self.coeffs = self._strip_trailing_zeros(coeffs)

    @staticmethod
    def _strip_trailing_zeros(coeffs: List[Union[int, float]]) -> List[Union[int, float]]:
        """Remove trailing zeros to maintain canonical form."""
        while len(coeffs) > 1 and coeffs[-1] == 0:
            coeffs.pop()
        return coeffs

    def degree(self) -> int:
        """Return the degree of the polynomial."""
        return len(self.coeffs) - 1

    def __call__(self, x: Union[int, float, Iterable[Union[int, float]]]) -> Union[int, float, List[Union[int, float]]]:
        """Evaluate the polynomial at one or more points.

        Args:
            x: A single numeric value or an iterable of numeric values.

        Returns:
            Either a single numeric result or a list of results.
        """
        def eval_single(val: Union[int, float]) -> Union[int, float]:
            result = 0
            for coeff in reversed(self.coeffs):
                result = result * val + coeff
            return result

        # Handle list, tuple, set, numpy arrays, etc.
        if isinstance(x, Iterable) and not isinstance(x, (str, bytes)):
            return [eval_single(val) for val in x]
        else:
            return eval_single(x)

    def __repr__(self) -> str:
        """Unambiguous string representation."""
        return f"Polynomial({self.coeffs})"

    def __str__(self) -> str:
        """Human-readable polynomial form."""
        terms = []
        for power, coeff in enumerate(self.coeffs):
            if coeff == 0:
                continue
            if power == 0:
                terms.append(f"{coeff}")
            elif power == 1:
                terms.append(f"{coeff}x")
            else:
                terms.append(f"{coeff}x^{power}")
        return " + ".join(terms) if terms else "0"

    def __eq__(self, other: object) -> bool:
        """Check equality with another Polynomial."""
        if not isinstance(other, Polynomial):
            return NotImplemented
        return self.coeffs == other.coeffs
