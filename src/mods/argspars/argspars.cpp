#include "argspars.hpp"

ArgsParser::ArgsParser()
{
    keys_ = buildKeys();
    parser_.setAppName("pushk2pre2spc");
    parser_.setAppDesc("representation analysis tool");
}

bool ArgsParser::parse(int argc, char *argv[])
{
    verr status = parser_.ParseCommandLine(keys_, argc, argv);
    if (status != vok)
        return false;
    extractParams();
    return true;
}

const ArgsParser::Params &ArgsParser::params() const noexcept
{
    return params_;
}

void ArgsParser::showUsage()
{
    parser_.ShowUsage(keys_);
}

bool ArgsParser::hasUnexpectedArgs() const
{
    return !parser_.singles().empty();
}

std::vector<VHArgsParser::VHArgTypeBase> ArgsParser::buildKeys()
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

void ArgsParser::extractParams()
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
