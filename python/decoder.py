import random
import math
from itertools import combinations
from collections import Counter

limit = 20000

def gf_lagrange(points, values, field):
    n = len(points)
    poly_acc = [0] * n
    for i in range(n):
        basis, denom = [1], 1
        for j in range(n):
            if i == j: continue
            new_basis = [0] * (len(basis) + 1)
            for k, c in enumerate(basis):
                new_basis[k+1] = field.add(new_basis[k+1], c)
                new_basis[k] = field.add(new_basis[k], field.mul(c, points[j]))
            basis, denom = new_basis, field.mul(denom, field.add(points[i], points[j]))
        scale = field.div(values[i], denom)
        for k, c in enumerate(basis):
            if k < n: poly_acc[k] = field.add(poly_acc[k], field.mul(c, scale))
    return tuple(poly_acc)

class Decoder:
    def __init__(self, codeword, field, n, k, eval_points):
        self.codeword, self.field, self.n, self.k, self.eval_points = codeword, field, n, k, eval_points

    def decode_to_file(self, filename):
        counter = Counter()
        total_combos = math.comb(self.n, self.k)
        
        # SPEED OPTIMIZATION: 
        # If combinations are > 2000, we sample. This is much faster.
        if total_combos > limit:
            print(f"Large problem detected ({total_combos} combinations). Using randomized sampling...")
            indices_list = list(range(self.n))
            for _ in range(limit):
                subset = random.sample(indices_list, self.k)
                pts = [self.eval_points[i] for i in subset]
                vals = [self.codeword[i] for i in subset]
                counter[gf_lagrange(pts, vals, self.field)] += 1
        else:
            for indices in combinations(range(self.n), self.k):
                pts = [self.eval_points[i] for i in indices]
                vals = [self.codeword[i] for i in indices]
                counter[gf_lagrange(pts, vals, self.field)] += 1
        
        with open(filename, "w", encoding='utf-8') as f:
            for coeffs, count in counter.most_common(20):
                msg = "".join(chr(int(c)) for c in coeffs)
                f.write(f"Confidence: {count} | Decoded: {msg}\n")