#include <iostream>
#include <vector>
#include <string>
#include "gf256.hpp"
#include "polynomial.hpp"
#include "decoder.hpp"
#include "corruptor.hpp"
#include "block_manager.hpp"

int main() {
    // 1. Setup
    GF256 field;
    Corruptor corruptor(field);
    
    std::string long_message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Morbi imperdiet euismod est id rhoncus. Nulla vitae ipsum in quam pharetra tempor sed quis tellus. Ut blandit commodo sem a semper. Pellentesque volutpat ligula commodo, varius libero id, placerat leo. Suspendisse suscipit nisl eu egestas suscipit. Vivamus vel ligula tristique, tempus nulla et, auctor enim. Duis facilisis tortor eget quam pellentesque, sed efficitur lacus scelerisque. Mauris eget magna a turpis consequat pulvinar eu et massa. Duis porta sollicitudin dolor sed ultricies. Suspendisse vel dignissim ligula. Fusce sodales porttitor dui. Donec dapibus tempus nulla commodo faucibus. Aliquam vitae massa sed dolor tristique eleifend vitae et metus.";
    
    // Parameters per block
    int K = 16;  // Message bytes per block
    int N = 24;  // Total bytes per block (8 parity bytes = can fix 4 errors)
    std::vector<uint8_t> eval_points(N);
    for(int i = 0; i < N; ++i) eval_points[i] = i;

    std::cout << "--- Reed-Solomon Block Processing ---" << std::endl;
    std::cout << "Original Message Length: " << long_message.length() << " bytes" << std::endl;

    // 2. Split into blocks
    auto blocks = BlockManager::split(long_message, K);
    std::vector<std::vector<uint8_t>> all_encoded;

    // 3. Encode each block
    for (auto& block : blocks) {
        Polynomial poly(block, field);
        std::vector<uint8_t> codeword;
        for (uint8_t p : eval_points) {
            codeword.push_back(poly.evaluate(p));
        }
        all_encoded.push_back(codeword);
    }

    // 4. Corrupt and Decode
    std::cout << "Processing " << all_encoded.size() << " blocks..." << std::endl;
    std::string final_reconstructed = "";

    for (size_t i = 0; i < all_encoded.size(); ++i) {
        std::vector<uint8_t> received = all_encoded[i];
        
        // Corrupt: Add 3 random errors to this specific block
        corruptor.random_errors(received, 3);

        // Decode: Using the list decoder logic
        Decoder decoder(received, field, N, K, eval_points);
        
        // For this implementation, we grab the most likely candidate (Confidence 1)
        // In a real systematic block-decoder, you'd use Syndrome Decoding for O(N log N) speed
        std::vector<uint8_t> decoded_coeffs = decoder.get_best_candidate();
        
        for (uint8_t c : decoded_coeffs) {
            if (c != 0) final_reconstructed += (char)c; // Remove padding
        }
    }

    std::cout << "\n--- Results ---" << std::endl;
    std::cout << "Decoded Message: " << final_reconstructed << std::endl;

    return 0;
}