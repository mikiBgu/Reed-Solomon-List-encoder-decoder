class GF256:
    def __init__(self, prim_poly=0x11d):
        self.prim_poly = prim_poly
        self.exp = [0] * 512
        self.log = [0] * 256
        self._build_tables()

    def _build_tables(self):
        x = 1
        for i in range(255):
            self.exp[i] = x
            self.exp[i + 255] = x
            self.log[x] = i
            x <<= 1
            if x & 0x100:
                x ^= self.prim_poly
                
    def add(self, a, b): return a ^ b
    def sub(self, a, b): return a ^ b
    def mul(self, a, b):
        if a == 0 or b == 0: return 0
        return self.exp[self.log[a] + self.log[b]]
    
    def div(self, a, b):
        if b == 0: raise ZeroDivisionError()
        if a == 0: return 0
        return self.exp[self.log[a] + 255 - self.log[b]]