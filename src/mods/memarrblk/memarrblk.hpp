#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/// @brief In-memory block of bytes loaded from a binary file.
class MemArrBlk {
public:
    /// @brief Result of loading a data block from a file.
    enum class LoadStatus {
        Ok,      ///< Block loaded successfully.
        Bounds,  ///< Requested range is outside the file.
        IoError  ///< File cannot be opened/read or memory allocation failed.
    };

    /// @brief Constructs an empty block.
    MemArrBlk() = default;

    /// @brief Loads a data block from a binary file.
    /// @param filename Path to the file.
    /// @param offset Offset in bytes from the start of the file.
    /// @param length Number of bytes to read (0 = read to end of file).
    /// @return LoadStatus describing the result.
    LoadStatus load(const std::string &filename, std::size_t offset = 0,
                    std::size_t length = 0);

    /// @brief Access to the loaded data (read only).
    /// @return Loaded bytes.
    const std::vector<uint8_t> &data() const noexcept;

    /// @brief Checks whether data is loaded.
    /// @return true if the internal buffer is empty.
    bool empty() const noexcept;

    /// @brief Size of the loaded block.
    /// @return Number of loaded bytes.
    std::size_t size() const noexcept;

private:
    std::vector<uint8_t> data_;
};
