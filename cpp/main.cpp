#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include "gf256.hpp"
#include "block_manager.hpp"
#include "polynomial.hpp"
#include "decoder.hpp"
#include "corruptor.hpp"

int main()
{
    GF256 field;
    Corruptor corruptor(field);

    // SETUP
    std::string message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Cras pretium mattis ante vel porta. "
                          "Praesent dignissim sem justo, et efficitur elit consectetur quis. Nam fermentum facilisis aliquet. "
                          "Morbi nec erat eget tortor molestie euismod. Suspendisse imperdiet aliquam massa, nec hendrerit magna. "
                          "Donec a leo consectetur, varius dolor ac, accumsan neque. Integer posuere interdum luctus. Proin a velit est. "
                          "Vestibulum hendrerit nulla sit amet fermentum facilisis. Duis sagittis turpis justo, ut molestie sem mollis in. "
                          "Lorem ipsum dolor sit amet, consectetur adipiscing elit.\n"
                          "Pellentesque habitant morbi tristique senectus et netus et malesuada fames ac turpis egestas. "
                          "Vestibulum ut aliquet magna, pulvinar volutpat magna. Nunc feugiat elit quis ligula tempus, at scelerisque purus interdum. "
                          "Donec accumsan vestibulum mauris, at posuere justo pulvinar at. Vestibulum fringilla odio a risus bibendum egestas. "
                          "Quisque congue massa nec lacus volutpat blandit. Duis finibus lorem dolor. Nunc sapien turpis, cursus id sagittis vel, "
                          "bibendum eu magna. Nunc tempor faucibus tempus. Maecenas id odio posuere est venenatis aliquam sed non ligula. "
                          "Vestibulum dictum metus fermentum, consectetur ligula ac, molestie purus. Cras id urna a orci consectetur egestas "
                          "eu vel ligula. Donec in euismod eros. Ut volutpat ipsum sed arcu placerat euismod. Vivamus vestibulum fringilla rhoncus. "
                          "Aenean a nibh accumsan, feugiat enim ac, efficitur felis.";
    size_t k = 180;
    size_t n = 255;            // 255 max
    size_t errors_to_add = 30; // The theoretical limit is (n - k) / 2, but have fun with it!

    std::cout << "--- Reed-Solomon Sudan Demo ---" << std::endl;
    std::cout << "Params: k=" << k << ", n=" << n << ", Errors=" << errors_to_add << std::endl;
    std::cout << "Original: " << message << "\n"
              << std::endl;

    auto blocks = BlockManager::split(message, k);
    std::vector<uint8_t> eval_points(n);
    for (size_t i = 0; i < n; ++i)
        eval_points[i] = static_cast<uint8_t>(i + 1);

    std::string final_reconstruction = "";
    int total_ghosts = 0;

    // PROCESS
    std::cout << std::left << std::setw(10) << "BLOCK" << std::setw(15) << "CANDIDATES" << "RESULT" << std::endl;
    std::cout << "--------------------------------------------" << std::endl;

    for (size_t b = 0; b < blocks.size(); ++b)
    {
        // Encode
        Polynomial poly(blocks[b], field);
        std::vector<uint8_t> codeword;
        for (uint8_t p : eval_points)
            codeword.push_back(poly.evaluate(p));

        // Corrupt
        std::vector<uint8_t> received = codeword;
        corruptor.random_errors(received, errors_to_add);

        // Decode
        Decoder decoder(received, field, n, k, eval_points);
        auto candidates = decoder.get_list();

        // SILENT SELECTION
        std::string block_text = "???";
        if (!candidates.empty())
        {
            // Since Decoder::get_list() sorts by Hamming distance,
            // the 0th candidate is our best guess.
            std::vector<uint8_t> best = candidates[0];
            block_text = "";
            for (uint8_t val : best)
                block_text += (char)val;
            final_reconstruction += block_text;
            total_ghosts += (candidates.size() - 1);
        }
        else
        {
            final_reconstruction += "????";
        }

        // Clean single line per block
        std::cout << std::left << std::setw(10) << b
                  << std::setw(15) << candidates.size()
                  << "'" << block_text << "'" << std::endl;
    }

    // FINAL REVEAL
    std::cout << "--------------------------------------------" << std::endl;
    std::cout << "\n[RECONSTRUCTED]: " << final_reconstruction << std::endl;
    std::cout << "[ANALYSIS]: Decoded with " << total_ghosts << " ghost candidates ignored." << std::endl;

    return 0;
}
