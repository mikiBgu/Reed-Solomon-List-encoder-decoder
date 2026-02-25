#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include "gf256.hpp"
#include "block_manager.hpp"
#include "polynomial.hpp"
#include "decoder.hpp"
#include "corruptor.hpp"

struct SingleTestResult
{
    bool success;
    double avg_candidates_per_block;
};

struct AggregatedResult
{
    double success_rate;
    double overall_avg_candidates;
};

// Runs a single encoding/decoding cycle
SingleTestResult run_single_test(const std::string &message, size_t k, size_t n, size_t errors, GF256 &field, Corruptor &corruptor)
{
    auto blocks = BlockManager::split(message, k);
    std::vector<uint8_t> eval_points(n);
    for (size_t i = 0; i < n; ++i)
        eval_points[i] = static_cast<uint8_t>(i + 1);

    bool all_blocks_success = true;
    int total_candidates = 0;

    for (size_t b = 0; b < blocks.size(); ++b)
    {
        Polynomial poly(blocks[b], field);
        std::vector<uint8_t> codeword;
        for (uint8_t p : eval_points)
            codeword.push_back(poly.evaluate(p));

        std::vector<uint8_t> received = codeword;
        corruptor.random_errors(received, errors);

        Decoder decoder(received, field, n, k, eval_points);
        std::vector<std::vector<uint8_t>> candidates = decoder.get_list();

        total_candidates += candidates.size();
        if (candidates.empty())
            all_blocks_success = false;
    }

    double avg_candidates = blocks.empty() ? 0 : static_cast<double>(total_candidates) / blocks.size();
    return {all_blocks_success, avg_candidates};
}

// Runs 50 times and averages
AggregatedResult run_multiple_tests(int iterations, const std::string &message, size_t k, size_t n, size_t errors, GF256 &field, Corruptor &corruptor)
{
    int success_count = 0;
    double sum_avg_candidates = 0;

    for (int i = 0; i < iterations; ++i)
    {
        SingleTestResult res = run_single_test(message, k, n, errors, field, corruptor);
        if (res.success)
            success_count++;
        sum_avg_candidates += res.avg_candidates_per_block;
    }

    return {static_cast<double>(success_count) / iterations, sum_avg_candidates / iterations};
}

int main()
{
    GF256 field;
    Corruptor corruptor(field);

    std::string test_message = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. "
                               "Donec in venenatis lectus. Ut vitae nisl id felis hendrerit faucibus. "
                               "Vivamus venenatis luctus nisi, in rhoncus tellus volutpat ut.";

    int iterations = 50;

    // 1. Define the varieties you want to test!
    std::vector<size_t> k_values = {2, 4, 6};                               // Block sizes
    std::vector<size_t> n_values = {40, 60, 80};                            // Codeword lengths
    std::vector<size_t> error_rates = {10, 15, 20, 25, 30, 35, 40, 45, 50}; // Error amounts

    std::ofstream outfile("simulation_results.txt");
    outfile << "k,n,errors,success_rate,avg_candidates\n";

    std::cout << "Running massive simulation grid...\n";

    // 2. The Nested Loops
    for (size_t k : k_values)
    {
        for (size_t n : n_values)
        {
            for (size_t errors : error_rates)
            {

                // Skip impossible setups (you can't have more errors than the codeword length)
                // We also skip if errors are extremely close to n to avoid infinite/crashing math
                if (errors >= n - 2)
                    continue;

                std::cout << "Testing k=" << k << ", n=" << n << ", errors=" << errors << "... " << std::flush;

                AggregatedResult res = run_multiple_tests(iterations, test_message, k, n, errors, field, corruptor);

                outfile << k << "," << n << "," << errors << "," << res.success_rate << "," << res.overall_avg_candidates << "\n";

                std::cout << "Success: " << (res.success_rate * 100) << "% (Avg Cands: " << res.overall_avg_candidates << ")\n";
            }
        }
    }

    outfile.close();
    std::cout << "\nFinished! Dataset saved to simulation_results.txt\n";
    return 0;
}
