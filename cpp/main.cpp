#include <iostream>
#include <vector>
#include "gf256.hpp"
#include "polynomial.hpp"
#include "decoder.hpp"
#include "corruptor.hpp"

int main() {
    GF256 field;
    Corruptor corruptor(field);

    // 1. Original String
    std::string long_message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Donec in venenatis lectus. Ut vitae nisl id felis hendrerit faucibus. Vivamus venenatis luctus nisi, in rhoncus tellus volutpat ut. Donec vitae leo ligula. Etiam eget consequat elit, id aliquet tortor. Cras vitae pretium nulla. Cras facilisis leo vitae lacinia rutrum. Sed volutpat magna quis ante tincidunt placerat. Donec id velit ut purus dapibus porttitor. Duis commodo, ligula vel gravida placerat, mi arcu euismod diam, in viverra leo diam ut elit. Morbi vehicula, urna posuere fringilla efficitur, augue odio finibus dolor, quis pretium est urna ut est. Phasellus ultrices, dui placerat rutrum faucibus, orci nisl vehicula sem, id tempus velit tortor quis lectus. Vivamus tellus est, faucibus ut mollis sit amet, faucibus vel neque.";
    std::cout << "Original String: " << long_message << "\n" << std::endl;

    // 2. Start Encoding
    std::cout << "--- Starting Encoding ---" << std::endl;
    Polynomial poly(long_message, field);
    std::vector<uint8_t> eval_points(long_message.length());
    for (int i = 0; i < long_message.length(); ++i) eval_points[i] = i;

    std::vector<uint8_t> codeword;
    for (uint8_t p : eval_points) codeword.push_back(poly.evaluate(p));

    // 3. Simulate Received Data with Errors
    std::cout << "\n--- Simulating Received Data with Errors ---" << std::endl;
    std::vector<uint8_t> received = codeword;
    corruptor.random_errors(received, 4);

    // 4. Decoding
    Decoder decoder(received, field, long_message.length(), long_message.length() + 4, eval_points);
    std::vector<uint8_t> decoded_coeffs = decoder.get_best_candidate();

    // Reconstructing the decoded string
    std::string block_str = "";
    for (uint8_t c : decoded_coeffs) {
        if (c != 0) block_str += (char)c;
    }

    // 5. Final Reconstructed Result
    std::cout << "\n--- Final Result ---" << std::endl;
    std::cout << "Decoded String: " << block_str << std::endl;

    return 0;
}
