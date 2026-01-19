from typing import List, Union, Iterable

class Polynomial:
    def __init__(self, coeffs: List[int], field):
        self.field = field
        while len(coeffs) > 1 and coeffs[-1] == 0:
            coeffs.pop()
        self.coeffs = list(coeffs)

    @classmethod
    def from_string(cls, text: str, field):
        coeffs = [ord(c) for c in text]
        return cls(coeffs, field)

    def __call__(self, x: Union[int, Iterable[int]]) -> Union[int, List[int]]:
        def eval_single(val: int) -> int:
            result = 0
            for coeff in reversed(self.coeffs):
                result = self.field.add(self.field.mul(result, val), coeff)
            return result
        if isinstance(x, Iterable):
            return [eval_single(v) for v in x]
        return eval_single(x)

    def __repr__(self):
        return f"Polynomial({self.coeffs})"