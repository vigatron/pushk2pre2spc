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
    ArgsParser()
    {
        keys_ = buildKeys();
        parser_.setAppName("pushk2pre2spc");
        parser_.setAppDesc("representation analysis tool");
    }

    /// @brief Parses the command line into Params.
    /// @param argc Number of command line arguments.
    /// @param argv Command line arguments.
    /// @return true on success, false on parse error (the library has
    ///         already reported the error via verrmsg()).
    bool parse(int argc, char *argv[])
    {
        verr status = parser_.ParseCommandLine(keys_, argc, argv);
        if (status != vok)
            return false;
        extractParams();
        return true;
    }

    /// @brief Returns the parsed parameters.
    /// @return Reference to the internally stored Params.
    const Params &params() const noexcept { return params_; }

    /// @brief Prints the usage information for all registered keys.
    void showUsage() { parser_.ShowUsage(keys_); }

    /// @brief Checks whether unexpected positional arguments were given.
    /// @return true if at least one positional (non-key) argument exists.
    bool hasUnexpectedArgs() const { return !parser_.singles().empty(); }

private:
    /// @brief Builds the list of vhlibargs keys for this program.
    /// @return Vector with one entry per CLI key from AGENTS.md.
    static std::vector<VHArgsParser::VHArgTypeBase> buildKeys()
    {
        using namespace VHArgsParser;
        std::vector<VHArgTypeBase> keys;
        keys.push_back(VHCLIArgOpt("-v", false, "Show app version"));
        keys.push_back(VHCLIArgOpt("--version", false, "Show app version"));
        keys.push_back(VHCLIArgOpt("-h", false, "Show Usage"));
        keys.push_back(VHCLIArgOpt("--help", false, "Show Usage"));
        keys.push_back(VHCLIArgFile("-srcfile", "", "Set source file name"));
        keys.push_back(VHCLIArgFile("-statfile", "", "Create stat file with syms spectrum, optional"));
        keys.push_back(VHCLIArgInt("-offset", 0, 0, 65535, "Offset (0..65535, default 0)"));
        keys.push_back(VHCLIArgInt("-size", 0, 0, 1024 * 1024 * 1024, "Bytes to read (0 = full file, max 1 GB)"));
        keys.push_back(VHCLIArgOpt("-show-in-params", false, "Show input parameters"));
        keys.push_back(VHCLIArgOpt("-show-bin-map", false, "Show binary (HEX) map"));
        keys.push_back(VHCLIArgOpt("-show-txt-map", false, "Show text map"));
        keys.push_back(VHCLIArgOpt("-show-size", false, "Show distinct symbol count"));
        keys.push_back(VHCLIArgOpt("-show-json-out", false, "Show JSON output"));
        return keys;
    }

    /// @brief Copies all key values from the vhlibargs parser into Params.
    void extractParams()
    {
        using namespace VHArgsParser;
        params_.help          = parser_.GetOpt("-h") || parser_.GetOpt("--help");
        params_.version       = parser_.GetOpt("-v") || parser_.GetOpt("--version");
        params_.srcfile       = parser_.GetFileName("-srcfile");
        params_.statfile      = parser_.GetFileName("-statfile");
        params_.offset        = static_cast<uint32_t>(parser_.GetInt("-offset"));
        params_.size          = static_cast<uint32_t>(parser_.GetInt("-size"));
        params_.show_in_params = parser_.GetOpt("-show-in-params");
        params_.show_bin_map   = parser_.GetOpt("-show-bin-map");
        params_.show_txt_map   = parser_.GetOpt("-show-txt-map");
        params_.show_size      = parser_.GetOpt("-show-size");
        params_.show_json_out  = parser_.GetOpt("-show-json-out");

        // Default output: -show-size when no result output is selected.
        // (-show-in-params alone does not count as a result output.)
        if (!params_.show_bin_map && !params_.show_txt_map &&
            !params_.show_size && !params_.show_json_out)
            params_.show_size = true;
    }

    VHArgsParser::VHCmdLineParser parser_;
    std::vector<VHArgsParser::VHArgTypeBase> keys_;
    Params params_;
};
