#ifndef BLOCK_MANAGER_HPP
#define BLOCK_MANAGER_HPP

#include <vector>
#include <cstdint>

class BlockManager
{
public:
    static std::vector<std::vector<uint8_t>> split(const std::string &text, size_t blockSize)
    {
        std::vector<std::vector<uint8_t>> splitWord;
        for (size_t i = 0; i < text.length(); i += blockSize)
        {
            size_t end = std::min(i + blockSize, text.length());
            std::vector<uint8_t> block(text.begin() + i, text.begin() + end);
            // Padding if the last block is too small
            while (block.size() < blockSize)
                block.push_back(0);
            splitWord.push_back(block);
        }
        return splitWord;
    }
};

#endif