from encoder import Encoder
from decoder import Decoder


def main() -> None:
    """Simple test harness for the Polynomial class."""
    print("Polynomial class test:")
    e = Encoder([2,3,-5,1])  # Represents 1 + 2x + 3x²
    print(f"p(x) = {e.polynomial}")
    outWord = e.codeWord()
    print(f"Code Word: {outWord}")
    decoder = Decoder([-7,2,6,-4,-7,-2])
    subsets = decoder.generate_subsets()

    print("All subsets:\n")
    for i, (pts, vals) in enumerate(subsets, 1):
        print(f"{i:2d}. points = {pts}, values = {vals}")

    decoder.decode()
    

if __name__ == "__main__":
    main()
