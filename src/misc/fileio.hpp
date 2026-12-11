#pragma once

#include <string>

/// @brief Result of checking a source file path.
enum class SrcCheck {
    Ok,          ///< Path is an existing regular file.
    Missing,     ///< Path does not exist or is not a regular file.
    AccessError  ///< Filesystem access error while checking the path.
};

/// @brief Checks that a path points to an existing regular file.
/// @param path Path to check.
/// @return SrcCheck::Ok on success, SrcCheck::Missing if the path is absent or
///         is not a regular file, SrcCheck::AccessError on a filesystem error.
SrcCheck checkSrcfile(const std::string &path);

/// @brief Checks whether two paths refer to the same file.
/// @details Resolves both paths to their absolute normal form and additionally
///          compares them with std::filesystem::equivalent when possible
///          (this also detects hard links and symlinks).
/// @param first First path.
/// @param second Second path.
/// @return true if both paths refer to the same file, false otherwise.
bool isSameFile(const std::string &first, const std::string &second);
