#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <atomic>
//#include <mutex>
#include <iomanip>
#include "gf256.hpp"
#include "polynomial.hpp"
#include "decoder.hpp"
#include "corruptor.hpp"
#include "block_manager.hpp"

// Helper to print hex for encoded data
// void print_hex(const std::vector<uint8_t>& data) {
//     for (auto b : data) {
//         std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)b << " ";
//     }
//     std::cout << std::dec << std::endl;
// }

int main() {
    GF256 field;
    Corruptor corruptor(field);
    
    // 1. Original String
    std::string long_message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Donec in venenatis lectus. Ut vitae nisl id felis hendrerit faucibus. Vivamus venenatis luctus nisi, in rhoncus tellus volutpat ut. Donec vitae leo ligula. Etiam eget consequat elit, id aliquet tortor. Cras vitae pretium nulla. Cras facilisis leo vitae lacinia rutrum. Sed volutpat magna quis ante tincidunt placerat. Donec id velit ut purus dapibus porttitor. Duis commodo, ligula vel gravida placerat, mi arcu euismod diam, in viverra leo diam ut elit. Morbi vehicula, urna posuere fringilla efficitur, augue odio finibus dolor, quis pretium est urna ut est. Phasellus ultrices, dui placerat rutrum faucibus, orci nisl vehicula sem, id tempus velit tortor quis lectus. Vivamus tellus est, faucibus ut mollis sit amet, faucibus vel neque.";
    std::cout << "Original String: " << long_message << "\n" << std::endl;
    
    int K = 16, N = 24; // Small blocks for clear printing
    std::vector<uint8_t> eval_points(N);
    for(int i = 0; i < N; ++i) eval_points[i] = i;

    // 2. Start Encoding
    std::cout << "--- Starting Encoding ---" << std::endl;
    auto blocks = BlockManager::split(long_message, K);
    std::vector<std::vector<uint8_t>> all_encoded;

    for (size_t i = 0; i < blocks.size(); ++i) {
        Polynomial poly(blocks[i], field);
        std::vector<uint8_t> codeword;
        for (uint8_t p : eval_points) codeword.push_back(poly.evaluate(p));
        all_encoded.push_back(codeword);
        
        // std::cout << "Encoded Block " << i << ": ";
        // print_hex(codeword);
    }

    // 3. Multithreaded Decoding
    std::cout << "\n--- Starting Parallel Decoding (" << std::thread::hardware_concurrency() << " threads) ---" << std::endl;
    
    std::vector<std::string> results(all_encoded.size());
    std::atomic<size_t> current_block_idx(0);
    //std::mutex cout_mutex;

    auto worker = [&]() {
        while (true) {
            size_t i = current_block_idx.fetch_add(1);
            if (i >= all_encoded.size()) break;

            // Simulating received data with errors
            std::vector<uint8_t> received = all_encoded[i];
            corruptor.random_errors(received, 4); 

            Decoder decoder(received, field, N, K, eval_points);
            std::vector<uint8_t> decoded_coeffs = decoder.get_best_candidate();

            std::string block_str = "";
            for (uint8_t c : decoded_coeffs) {
                if (c != 0) block_str += (char)c;
            }

            results[i] = block_str;

            // {
            //     std::lock_guard<std::mutex> lock(cout_mutex);
            //     std::cout << "Decoded Block " << i << " -> \"" << block_str << "\"" << std::endl;
            // }
        }
    };

    std::vector<std::thread> thread_pool;
    for (unsigned int t = 0; t < std::thread::hardware_concurrency(); ++t) {
        thread_pool.emplace_back(worker);
    }
    for (auto& t : thread_pool) t.join();

    // 4. Final Reconstructed Result
    std::string final_reconstructed = "";
    for (const auto& s : results) final_reconstructed += s;

    std::cout << "\n--- Final Result ---" << std::endl;
    std::cout << "Decoded String: " << final_reconstructed << std::endl;

    return 0;
}