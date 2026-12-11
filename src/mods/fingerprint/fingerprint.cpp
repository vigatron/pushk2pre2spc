#include "fingerprint.hpp"

#include <array>
#include <cstddef>
#include <iostream>

namespace {
constexpr char HEX_DIGITS[] = "0123456789ABCDEF";
} // namespace

Fingerprint::Fingerprint(const uint8_t *data) : fng(data) {}

void Fingerprint::printHex() const
{
    std::array<uint8_t, Fingerprint::HEX_BLOCKS> packed{};
    for (int i = 0; i < SIZE; ++i) {
        const int byteIndex = i >> 3;
        const uint8_t mask = static_cast<uint8_t>(1u << (7 - (i % 8)));
        if (fng[i])
            packed[static_cast<std::size_t>(byteIndex)] |= mask;
    }
    for (uint8_t value : packed)
        std::cout << HEX_DIGITS[(value >> 4) & 0xF] << HEX_DIGITS[value & 0xF];
    std::cout << '\n';
}

void Fingerprint::printText() const
{
    for (int i = 0; i < SIZE; ++i) {
        std::cout << (fng[i] ? '#' : '.');
        if ((i + 1) % LINE_WIDTH == 0)
            std::cout << '\n';
    }
}

void Fingerprint::printCount() const
{
    int count = 0;
    for (int i = 0; i < SIZE; ++i)
        count += fng[i] ? 1 : 0;
    std::cout << count << '\n';
}

void Fingerprint::printJson() const
{
    std::cout << "{ \"fingerprint\": [";
    for (int i = 0; i < SIZE; ++i) {
        std::cout << static_cast<int>(fng[i]);
        if (i < SIZE - 1)
            std::cout << ", ";
    }
    std::cout << "] }\n";
}
