import random
from galois_field import GF256
from polynomial import Polynomial
from encoder import Encoder
from decoder import Decoder

def main():
    field = GF256()
    
    # PARAMETERS ARE NOW FULLY CHANGEABLE
    message_text = "Hello world Pitz"
    num_errors = 6  # Try changing this to 2, 5, or 8!
    
    K = len(message_text)
    N = K + (2 * num_errors)
    EVAL_POINTS = list(range(N))
    
    # 1. Encode
    poly = Polynomial.from_string(message_text, field)
    encoder = Encoder(poly.coeffs, field, EVAL_POINTS)
    codeword = encoder.codeword

    # 2. Corrupt
    received = list(codeword)
    error_idx = random.sample(range(N), num_errors)
    for i in error_idx:
        received[i] = field.add(received[i], random.randint(1, 255))

    # 3. Decode (Fast)
    decoder = Decoder(received, field, N, K, EVAL_POINTS)
    decoder.decode_to_file("fast_output.txt")
    print(f"Decoding finished for N={N}, K={K}. Results in fast_output.txt")

if __name__ == "__main__":
    main()