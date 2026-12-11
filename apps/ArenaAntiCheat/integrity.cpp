#include "integrity.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>

namespace Arena
{
namespace
{

using Word = std::uint32_t;
using Block = std::array<unsigned char, 64>;

constexpr std::array<Word, 64> constants{
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

// SHA-256 compression, as specified in FIPS 180-4.
void compress(std::array<Word, 8>& state, const Block& block)
{
    std::array<Word, 64> words{};
    for (std::size_t index = 0; index < 16; ++index)
    {
        for (std::size_t byte = 0; byte < 4; ++byte)
        {
            words[index] = (words[index] << 8) | block[index * 4 + byte];
        }
    }
    for (std::size_t index = 16; index < words.size(); ++index)
    {
        const Word x = words[index - 15], y = words[index - 2];
        const Word sigma0 = std::rotr(x, 7) ^ std::rotr(x, 18) ^ (x >> 3);
        const Word sigma1 = std::rotr(y, 17) ^ std::rotr(y, 19) ^ (y >> 10);
        words[index] = words[index - 16] + sigma0 + words[index - 7] + sigma1;
    }

    auto [a, b, c, d, e, f, g, h] = state;
    for (std::size_t index = 0; index < words.size(); ++index)
    {
        const Word sum1 = std::rotr(e, 6) ^ std::rotr(e, 11) ^ std::rotr(e, 25);
        const Word choose = (e & f) ^ (~e & g);
        const Word temporary1 = h + sum1 + choose + constants[index] + words[index];
        const Word sum0 = std::rotr(a, 2) ^ std::rotr(a, 13) ^ std::rotr(a, 22);
        const Word majority = (a & b) ^ (a & c) ^ (b & c);
        h = g;
        g = f;
        f = e;
        e = d + temporary1;
        d = c;
        c = b;
        b = a;
        a = temporary1 + sum0 + majority;
    }
    const std::array result{a, b, c, d, e, f, g, h};
    for (std::size_t index = 0; index < state.size(); ++index)
    {
        state[index] += result[index];
    }
}

} // namespace

std::optional<std::string> sha256File(const std::filesystem::path& file)
{
    std::ifstream input(file, std::ios::binary);
    if (!input)
    {
        return std::nullopt;
    }
    std::array<Word, 8> state{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                              0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    Block block{};
    std::uint64_t bytes = 0;
    while (input.read(reinterpret_cast<char*>(block.data()), block.size()))
    {
        bytes += block.size();
        compress(state, block);
    }
    if (!input.eof() || input.bad())
    {
        return std::nullopt;
    }
    const auto tail = static_cast<std::size_t>(input.gcount());
    bytes += tail;
    block[tail] = 0x80;
    std::fill(block.begin() + tail + 1, block.end(), 0);
    if (tail >= 56)
    {
        compress(state, block);
        block.fill(0);
    }
    for (unsigned byte = 0; byte < 8; ++byte)
    {
        block[63 - byte] = static_cast<unsigned char>((bytes * 8) >> (byte * 8));
    }
    compress(state, block);

    constexpr std::string_view hex = "0123456789abcdef";
    std::string digest;
    digest.reserve(64);
    for (Word word : state)
    {
        for (int shift = 28; shift >= 0; shift -= 4)
        {
            digest.push_back(hex[(word >> shift) & 0xf]);
        }
    }
    return digest;
}

INTEGRITY verifyExecutable(const std::filesystem::path& executable)
{
    std::ifstream manifest(executable.parent_path() / "ArenaGame.sha256");
    std::string expected;
    std::string extra;
    if (!(manifest >> expected) || expected.size() != 64 ||
        expected.find_first_not_of("0123456789abcdef") != std::string::npos || manifest >> extra)
    {
        return INTEGRITY::MANIFEST_UNAVAILABLE;
    }
    const auto actual = sha256File(executable);
    if (!actual)
    {
        return INTEGRITY::EXECUTABLE_UNAVAILABLE;
    }
    return *actual == expected ? INTEGRITY::VERIFIED : INTEGRITY::MISMATCH;
}

} // namespace Arena
