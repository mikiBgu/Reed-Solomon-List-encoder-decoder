#include <iostream>
#include <vector>
#include "gf256.hpp"
#include "block_manager.hpp"
#include "polynomial.hpp"
#include "decoder.hpp"
#include "corruptor.hpp"


void print_decoded_list(const std::vector<std::vector<uint8_t>>& candidate_list) {
    std::cout << "\n--- Decoding Results (" << candidate_list.size() << " candidates found) ---" << std::endl;
    
    for (size_t i = 0; i < candidate_list.size(); ++i) {
        std::string candidate_str = "";
        for (uint8_t byte : candidate_list[i]) {
            // Filter out null terminators if your polynomial padding adds them
            if (byte != 0) {
                candidate_str += static_cast<char>(byte);
            }
        }
        std::cout << "[" << i << "]: " << candidate_str << std::endl;
    }
    std::cout << "------------------------------------------\n" << std::endl;
}


int main() {
    GF256 field;
    Corruptor corruptor(field);

    // 1. Original String
    std::string long_message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Vestibulum molestie tristique ornare. Praesent mauris dui, dapibus vitae lectus in, blandit consectetur ligula. Donec condimentum porta mauris at ullamcorper. Ut at eros eget tellus finibus blandit eget vel diam. Nam a malesuada diam, sed egestas mi. Etiam id vehicula nunc. Fusce ullamcorper, velit eu laoreet molestie, nisl lacus cursus justo, at mollis justo turpis in lorem. Duis commodo tellus mi, nec efficitur orci faucibus et. Quisque porta rhoncus augue ac pulvinar. Aenean nec iaculis odio. Curabitur eu purus mollis, molestie urna a, laoreet urna.";
    std::cout << "Original String: " << long_message << "\n" << std::endl;

    // 2. Split into Blocks
    // We use a block size (k) that leaves room for parity within the 255-limit.
    size_t k = 10; 
    size_t n = 30; // 40 bytes of redundancy per block
    auto blocks = BlockManager::split(long_message, k);

    // Define evaluation points once (1 to n)
    std::vector<uint8_t> eval_points(n);
    for (size_t i = 0; i < n; ++i) eval_points[i] = static_cast<uint8_t>(i + 1);

    std::string final_reconstructed = "";

    std::cout << "--- Processing " << blocks.size() << " Blocks ---" << std::endl;

    for (size_t b = 0; b < blocks.size(); ++b) {
        // Encode
        Polynomial poly(blocks[b], field);
        std::vector<uint8_t> codeword;
        for (uint8_t p : eval_points) codeword.push_back(poly.evaluate(p));

        // 3. Simulate Errors (e.g., 8 errors per block)
        std::vector<uint8_t> received = codeword;
        corruptor.random_errors(received, 10);

        // 4. Decode
        Decoder decoder(received, field, n, k, eval_points);
        std::vector<std::vector<uint8_t>> candidates = decoder.get_list();

        print_decoded_list(candidates);

        std::cout << "Block " << b << ": " << candidates.size() << " candidates found.";

        if (!candidates.empty()) {
            // Reconstruct string from the best candidate
            for (uint8_t c : candidates[0]) {
                if (c != 0) final_reconstructed += (char)c;
            }
            std::cout << " (Success)" << std::endl;
        } else {
            std::cout << " (Failed!)" << std::endl;
        }
    }

    // 5. Final Result
    std::cout << "\n--- Final Result ---" << std::endl;
    std::cout << "Decoded String: " << final_reconstructed << std::endl;

    return 0;
}