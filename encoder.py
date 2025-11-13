from polynomial import Polynomial
from typing import List, Union, Iterable
from constants import EVAL_POINTS

class Encoder:

    def __init__(self, word: List[Union[int, float]]):
        self.polynomial = Polynomial(word)
        self.codeword = self.polynomial(EVAL_POINTS)

    def codeWord(self) -> Union[int, float, List[Union[int, float]]]:
        return self.codeword