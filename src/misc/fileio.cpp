#include "fileio.hpp"

#include <filesystem>
#include <system_error>

namespace {

/// @brief Converts a path to an absolute normalized form.
/// @param path Source path.
/// @return Absolute normalized path, or the normalized input on error.
std::filesystem::path normalizedPath(const std::string &path)
{
    std::error_code ec;
    std::filesystem::path absolute = std::filesystem::absolute(path, ec);
    if (ec)
        absolute = std::filesystem::path(path);

    const std::filesystem::path normalized = std::filesystem::weakly_canonical(absolute, ec);
    if (!ec)
        return normalized;
    return absolute.lexically_normal();
}

} // namespace

SrcCheck checkSrcfile(const std::string &path)
{
    std::error_code ec;
    const bool exists = std::filesystem::exists(path, ec);
    if (ec)
        return SrcCheck::AccessError;
    if (!exists)
        return SrcCheck::Missing;

    const bool regular = std::filesystem::is_regular_file(path, ec);
    if (ec)
        return SrcCheck::AccessError;
    return regular ? SrcCheck::Ok : SrcCheck::Missing;
}

bool isSameFile(const std::string &first, const std::string &second)
{
    const std::filesystem::path firstPath = normalizedPath(first);
    const std::filesystem::path secondPath = normalizedPath(second);
    if (!firstPath.empty() && firstPath == secondPath)
        return true;

    std::error_code ec;
    if (!std::filesystem::exists(second, ec) || ec)
        return false;

    const bool equivalent = std::filesystem::equivalent(first, second, ec);
    return !ec && equivalent;
}
