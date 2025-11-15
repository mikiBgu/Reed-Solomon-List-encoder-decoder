from encoder import Encoder
from decoder import Decoder
from constants import MSG_LEN, TOTAL_LEN, EVAL_POINTS

def main() -> None:
    """Simple test harness for the Polynomial class."""
    print("Polynomial class test:")
    
    message = [2, 3, -5, 1]
    enc = Encoder(message)
    print(f"Original Polynomial: p(x) = {enc.polynomial}")
    
    correct_word = enc.codeWord()
    print(f"Correct Codeword: {correct_word}")
    
    received_word_with_2_errors = [-7, 2, 99, -4, 88, -2]
    print(f"Received Word (2 errors): {received_word_with_2_errors}")

    decoder = Decoder(received_word_with_2_errors)
    subsets = decoder.generate_subsets()

    print("\n--- Subsets (size C(6,4) = 15) ---")
    for i, (pts, vals) in enumerate(subsets, 1):
        print(f"{i:2d}. points = {pts}, values = {vals}")

    print("\n--- Voting Results ---")
    decoder.decode()
    

if __name__ == "__main__":
    main()