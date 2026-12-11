#pragma once

#include <cstdint>

/// @brief Prints the 256-byte symbol presence map in several formats.
class Fingerprint {
public:
    static constexpr int SIZE = 256;
    static constexpr int HEX_BLOCKS = SIZE / 8;
    static constexpr int LINE_WIDTH = 16;

    /// @brief Creates a printer for a presence map.
    /// @param data Pointer to a 256-byte array: non-zero = symbol present.
    explicit Fingerprint(const uint8_t *data);

    /// @brief Prints the compact HEX map (32 bytes, MSB first).
    void printHex() const;

    /// @brief Prints the 16x16 text map ('#' present, '.' absent).
    void printText() const;

    /// @brief Prints the number of distinct symbols.
    void printCount() const;

    /// @brief Prints the presence map as JSON.
    void printJson() const;

private:
    const uint8_t *fng;
};
