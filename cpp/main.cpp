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

// int main() {
//     GF256 field;
//     Corruptor corruptor(field);

//     // 1. Original String
//     std::string long_message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Donec in venenatis lectus. Ut vitae nisl id felis hendrerit faucibus. Vivamus venenatis luctus nisi, in rhoncus tellus volutpat ut. Donec vitae leo ligula. Etiam eget consequat elit.";
//     std::cout << "Original String: " << long_message << "\n" << std::endl;

//     // // 2. Start Encoding
//     // std::cout << "--- Starting Encoding ---" << std::endl;

//     // // Convert string to vector of uint8_t
//     // std::vector<uint8_t> message_bytes(long_message.begin(), long_message.end());

//     // // Now pass the vector to the constructor
//     // Polynomial poly(message_bytes, field);

//     // // Use size_t for the loop to fix the -Wsign-compare warning
//     // std::vector<uint8_t> eval_points(long_message.length());
//     // for (size_t i = 0; i < long_message.length(); ++i) {
//     //     eval_points[i] = static_cast<uint8_t>(i);
//     // }

//     // std::vector<uint8_t> codeword;
//     // for (uint8_t p : eval_points) codeword.push_back(poly.evaluate(p));

//     // // 3. Simulate Received Data with Errors
//     // std::cout << "\n--- Simulating Received Data with Errors ---" << std::endl;
//     // std::vector<uint8_t> received = codeword;
//     // corruptor.random_errors(received, 4);

//     // Decoder decoder(received, field, long_message.length(), long_message.length() + 4, eval_points);
//     // 2. Start Encoding
//     std::vector<uint8_t> message_bytes(long_message.begin(), long_message.end());
//     int k = message_bytes.size(); // The degree is k-1
//     int n = k + 40; // Let's add more redundancy (parity bytes)

//     Polynomial poly(message_bytes, field);

//     // Use points 1 to n (avoiding 0 helps with some Sudan edge cases)
//     std::vector<uint8_t> eval_points(n);
//     std::vector<uint8_t> codeword(n);
//     for (size_t i = 0; i < n; ++i) {
//         eval_points[i] = static_cast<uint8_t>(i + 1); 
//         codeword[i] = poly.evaluate(eval_points[i]);
//     }

//     // 3. Simulate Errors
//     std::vector<uint8_t> received = codeword;
//     corruptor.random_errors(received, 8); // Start with 2 errors to verify it works

//     // 4. Correct Parameters
//     Decoder decoder(received, field, n, k, eval_points);

//     // Get the full list instead of just the best one
//     std::vector<std::vector<uint8_t>> all_candidates = decoder.get_list();

//     // Use our new helper function
//     print_decoded_list(all_candidates);

//     //5. Final Reconstructed Result (Still using the best candidate for the final print)
//     if (!all_candidates.empty()) {
//         std::string best_str = "";
//         for (uint8_t c : all_candidates[0]) {
//             if (c != 0) best_str += (char)c;
//         }
//         std::cout << "Final Reconstructed Result: " << best_str << std::endl;
//     } else {
//         std::cout << "Decoding failed: No candidates found." << std::endl;
//     }

//     return 0;
// }

int main() {
    GF256 field;
    Corruptor corruptor(field);

    // 1. Original String
    std::string long_message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Donec in venenatis lectus. Ut vitae nisl id felis hendrerit faucibus. Vivamus venenatis luctus nisi, in rhoncus tellus volutpat ut. Donec vitae leo ligula. Etiam eget consequat elit.";
    std::cout << "Original String: " << long_message << "\n" << std::endl;

    // 2. Split into Blocks
    // We use a block size (k) that leaves room for parity within the 255-limit.
    size_t k = 4; 
    size_t n = 60; // 40 bytes of redundancy per block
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
        corruptor.random_errors(received, 28);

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