#include "memarrblk.hpp"

#include <fstream>
#include <new>
#include <stdexcept>

namespace {

/// @brief Determines the size of an open binary stream.
/// @param file Open input stream.
/// @param fileSize Output file size in bytes.
/// @return true on success, false on stream error.
bool queryFileSize(std::ifstream &file, std::size_t &fileSize)
{
    file.seekg(0, std::ios::end);
    if (!file)
        return false;

    const std::streampos endPos = file.tellg();
    if (endPos == std::streampos(-1))
        return false;

    fileSize = static_cast<std::size_t>(endPos);
    return true;
}

/// @brief Resolves the requested range against the file size.
/// @param offset Requested offset.
/// @param requested Requested length (0 = to end of file).
/// @param fileSize File size in bytes.
/// @param length Output resolved length.
/// @return true if the range is inside the file, false otherwise.
bool resolveRange(std::size_t offset, std::size_t requested,
                  std::size_t fileSize, std::size_t &length)
{
    if (offset >= fileSize)
        return false;

    length = (requested == 0) ? (fileSize - offset) : requested;
    return length <= fileSize - offset;
}

/// @brief Opens a binary file and determines its size.
/// @param filename Path to the file.
/// @param file Output stream.
/// @param fileSize Output file size in bytes.
/// @return true on success, false on stream error.
bool openSource(const std::string &filename, std::ifstream &file,
                std::size_t &fileSize)
{
    file.open(filename, std::ios::binary);
    if (!file)
        return false;
    return queryFileSize(file, fileSize);
}

/// @brief Allocates the destination buffer.
/// @param length Number of bytes.
/// @param data Destination vector.
/// @return true on success, false if allocation fails.
bool allocateBuffer(std::size_t length, std::vector<uint8_t> &data)
{
    try {
        data.resize(length);
    } catch (const std::bad_alloc &) {
        data.clear();
        return false;
    } catch (const std::length_error &) {
        data.clear();
        return false;
    }
    return true;
}

/// @brief Seeks to the requested offset and reads the block.
/// @param file Open input stream.
/// @param offset Offset in bytes from the start of the file.
/// @param length Number of bytes to read.
/// @param data Destination vector.
/// @return true on success, false on stream or allocation error.
bool readBlock(std::ifstream &file, std::size_t offset, std::size_t length,
               std::vector<uint8_t> &data)
{
    file.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    if (!file)
        return false;

    if (!allocateBuffer(length, data))
        return false;

    file.read(reinterpret_cast<char *>(data.data()),
              static_cast<std::streamsize>(length));
    if (!file) {
        data.clear();
        return false;
    }
    return true;
}

} // namespace

MemArrBlk::LoadStatus MemArrBlk::load(const std::string &filename,
                                      std::size_t offset,
                                      std::size_t length)
{
    data_.clear();

    std::ifstream file;
    std::size_t fileSize = 0;
    if (!openSource(filename, file, fileSize))
        return LoadStatus::IoError;

    if (!resolveRange(offset, length, fileSize, length))
        return LoadStatus::Bounds;

    if (!readBlock(file, offset, length, data_))
        return LoadStatus::IoError;

    return LoadStatus::Ok;
}

const std::vector<uint8_t> &MemArrBlk::data() const noexcept
{
    return data_;
}

bool MemArrBlk::empty() const noexcept
{
    return data_.empty();
}

std::size_t MemArrBlk::size() const noexcept
{
    return data_.size();
}
