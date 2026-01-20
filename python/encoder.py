from polynomial import Polynomial
from typing import List

class Encoder:
    def __init__(self, word: List[int], field, eval_points: List[int]):
        self.polynomial = Polynomial(word, field)
        self.codeword = self.polynomial(eval_points)

    def get_codeword(self) -> List[int]:
        return self.codeword