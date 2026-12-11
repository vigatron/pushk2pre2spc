#pragma once

// vhlibplatform.hpp must be included FIRST: it defines VHPLATFORM_INCLUDED
// together with the global verr/vok/verrmsg used by vhlibargs. Including
// argsparser.hpp before it triggers the standalone fallback in vhlibargs
// (macro definitions of verr/vok) and breaks the build.
#include "vhplatform.hpp"
#include "argsparser.hpp"

#include <cstdint>
#include <string>
#include <vector>

/// @brief Command-line parser wrapping the vhlibargs library.
///
/// Translates the vhlibargs key/value model into a plain Params struct
/// for the application. All keys are fixed (see AGENTS.md CLI table);
/// -h/--help and -v/--version are registered as distinct boolean options
/// because vhlibargs has no key aliases.
class ArgsParser {
public:
    /// @brief Parsed command-line parameters.
    struct Params {
        bool help{false};
        bool version{false};
        std::string srcfile;
        std::string statfile;
        uint32_t offset{0};
        uint32_t size{0};
        bool show_in_params{false};
        bool show_bin_map{false};
        bool show_txt_map{false};
        bool show_size{false};
        bool show_json_out{false};
    };

    /// @brief Constructs the parser and registers all CLI keys.
    ArgsParser();

    /// @brief Parses the command line into Params.
    /// @param argc Number of command line arguments.
    /// @param argv Command line arguments.
    /// @return true on success, false on parse error (the library has
    ///         already reported the error via verrmsg()).
    bool parse(int argc, char *argv[]);

    /// @brief Returns the parsed parameters.
    /// @return Reference to the internally stored Params.
    const Params &params() const noexcept;

    /// @brief Prints the usage information for all registered keys.
    void showUsage();

    /// @brief Checks whether unexpected positional arguments were given.
    /// @return true if at least one positional (non-key) argument exists.
    bool hasUnexpectedArgs() const;

private:
    /// @brief Builds the list of vhlibargs keys for this program.
    /// @return Vector with one entry per CLI key from AGENTS.md.
    static std::vector<VHArgsParser::VHArgTypeBase> buildKeys();

    /// @brief Copies all key values from the vhlibargs parser into Params.
    void extractParams();

    VHArgsParser::VHCmdLineParser parser_;
    std::vector<VHArgsParser::VHArgTypeBase> keys_;
    Params params_;
};
