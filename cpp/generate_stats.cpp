#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cstdlib>
#include <chrono>
#include <ctime>
#include "gf256.hpp"
#include "block_manager.hpp"
#include "polynomial.hpp"
#include "decoder.hpp"
#include "corruptor.hpp"

std::string generate_random_string(size_t length)
{
    std::string data = "";
    for (size_t i = 0; i < length; ++i)
    {
        data += static_cast<char>(std::rand() % 256);
    }
    return data;
}

struct SingleTestResult
{
    bool success;
    double avg_candidates_per_block;
    double decode_time_ms;
};

struct AggregatedResult
{
    double success_rate;
    double overall_avg_candidates;
    double avg_decode_time_ms;
};

SingleTestResult run_single_test(size_t data_length, size_t k, size_t n, size_t errors, GF256 &field, Corruptor &corruptor)
{
    std::string raw_data = generate_random_string(data_length);
    auto blocks = BlockManager::split(raw_data, k);

    std::vector<uint8_t> eval_points(n);
    for (size_t i = 0; i < n; ++i)
        eval_points[i] = static_cast<uint8_t>(i + 1);

    bool all_blocks_success = true;
    int total_candidates = 0;
    double total_time_ms = 0;

    for (size_t b = 0; b < blocks.size(); ++b)
    {
        Polynomial poly(blocks[b], field);
        std::vector<uint8_t> codeword;
        for (uint8_t p : eval_points)
            codeword.push_back(poly.evaluate(p));

        std::vector<uint8_t> received = codeword;
        corruptor.random_errors(received, errors);

        auto start_time = std::chrono::high_resolution_clock::now();
        Decoder decoder(received, field, n, k, eval_points);
        std::vector<std::vector<uint8_t>> candidates = decoder.get_list();
        auto end_time = std::chrono::high_resolution_clock::now();

        std::chrono::duration<double, std::milli> duration = end_time - start_time;
        total_time_ms += duration.count();
        total_candidates += candidates.size();

        bool found = false;
        for (const auto &cand : candidates)
        {
            if (cand == blocks[b])
            {
                found = true;
                break;
            }
        }
        if (!found)
            all_blocks_success = false;
    }

    double avg_candidates = blocks.empty() ? 0 : static_cast<double>(total_candidates) / blocks.size();
    double avg_time = blocks.empty() ? 0 : total_time_ms / blocks.size();
    return {all_blocks_success, avg_candidates, avg_time};
}

AggregatedResult run_multiple_tests(int iterations, size_t data_length, size_t k, size_t n, size_t errors, GF256 &field, Corruptor &corruptor)
{
    int success_count = 0;
    double sum_avg_candidates = 0;
    double sum_decode_time = 0;

    for (int i = 0; i < iterations; ++i)
    {
        SingleTestResult res = run_single_test(data_length, k, n, errors, field, corruptor);
        if (res.success)
            success_count++;
        sum_avg_candidates += res.avg_candidates_per_block;
        sum_decode_time += res.decode_time_ms;
    }

    return {(double)success_count / iterations, sum_avg_candidates / iterations, sum_decode_time / iterations};
}

int main()
{
    std::srand(std::time(nullptr));
    GF256 field;
    Corruptor corruptor(field);

    // Increase for smoother statistics
    int iterations = 100;

    // Test different message lengths
    std::vector<size_t> message_lengths = {32, 64, 128};
    std::vector<size_t> k_values = {2, 4, 6};
    std::vector<size_t> n_values = {40, 60, 80};

    // Added more specific error points to see the "cliff" clearly
    std::vector<size_t> error_rates = {5, 10, 15, 18, 20, 22, 25, 28, 30, 32, 35, 38, 40, 45, 50};

    std::ofstream outfile("simulation_results.txt");
    // Added data_length as a column so Python can separate the results
    outfile << "data_length,k,n,standard_rs_limit,errors,success_rate,avg_candidates,avg_decode_time_ms\n";

    std::cout << "Starting Diverse Simulation Grid..." << std::endl;

    for (size_t len : message_lengths)
    {
        for (size_t k : k_values)
        {
            for (size_t n : n_values)
            {
                size_t standard_rs_limit = (n - k) / 2;

                for (size_t errors : error_rates)
                {
                    if (errors >= n - 2)
                        continue;

                    std::cout << "Len=" << len << ", k=" << k << ", n=" << n << ", err=" << errors << "... " << std::flush;
                    AggregatedResult res = run_multiple_tests(iterations, len, k, n, errors, field, corruptor);

                    outfile << len << "," << k << "," << n << "," << standard_rs_limit << "," << errors << ","
                            << res.success_rate << "," << res.overall_avg_candidates << "," << res.avg_decode_time_ms << "\n";

                    std::cout << "Success: " << (res.success_rate * 100) << "%" << std::endl;
                }
            }
        }
    }

    outfile.close();
    std::cout << "\nFinished! Full diverse dataset saved to simulation_results.txt" << std::endl;
    return 0;
}
