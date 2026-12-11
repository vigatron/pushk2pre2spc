#include "main.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

/// @brief Application version (injected by CMake from project() VERSION).
#ifndef APP_VERSION
#define APP_VERSION "0.2.0"
#endif

/// @brief Maximum allowed source file size (1 GB).
static constexpr uint32_t MAX_FILE_SIZE = 1024 * 1024 * 1024; // 1 GB

/// @brief Prints the application name and version line.
/// @details Output format: "pushk2pre2spc Version X.Y.Z".
void printVersion()
{
    std::cout << "pushk2pre2spc Version " << APP_VERSION << "\n";
}

/// @brief Prints the version line followed by the CLI usage.
/// @param cli Configured argument parser (holds the key list for usage).
void printVersionAndUsage(ArgsParser &cli)
{
    printVersion();
    cli.showUsage();
}

/// @brief Writes the symbol spectrum to a binary stat file.
/// @param path Destination file path.
/// @param spectrum Per-symbol counts (spectrum[sym] = occurrences of sym).
/// @return true on success, false if the file cannot be created/written.
bool saveSpectrum(const std::string &path, const std::array<uint32_t, 256> &spectrum)
{
    std::ofstream out(path, std::ios::binary);
    if (!out)
        return false;
    out.write(reinterpret_cast<const char *>(spectrum.data()),
              static_cast<std::streamsize>(spectrum.size() * sizeof(uint32_t)));
    out.close();
    return out.good();
}

/// @brief Runs the fingerprint processing according to the parsed parameters.
/// @param p Parsed command-line parameters (see ArgsParser::Params).
/// @return Error code (see enErr).
int runproc(const ArgsParser::Params &p)
{
    MemArrBlk mblk;
    uint8_t fng[256] = {0};
    std::array<uint32_t, 256> spectrum{};
    Fingerprint printer(fng);

    // Show input parameters
    if (p.show_in_params)
    {
        std::cout << "Srcfile: " << p.srcfile << "\n"
                  << "Statfile: " << (p.statfile.empty() ? std::string("<none>") : p.statfile) << "\n"
                  << "Offset: " << p.offset << "\n"
                  << "Size: " << p.size << "\n";
    }

    // Check source
    if (!fileExists(p.srcfile))
        return enErr_srcfile_missed;

    // Check size limits (max 1 GB)
    if (p.size > MAX_FILE_SIZE)
        return enErr_file_too_big;

    std::error_code ec;
    const std::uintmax_t fileSize = std::filesystem::file_size(p.srcfile, ec);
    if (ec || fileSize > MAX_FILE_SIZE)
        return enErr_file_too_big;

    // Try to load the requested block
    if (!mblk.load(p.srcfile, p.offset, p.size))
        return enErr_srcfile_bounds;

    // Prepare presence map fng[] and symbol spectrum[]
    for (std::size_t i = 0; i < mblk.size(); i++)
    {
        uint8_t sym = mblk.data()[i];
        fng[sym] = 1;
        spectrum[sym]++;
    }

    // Optional stat file with the spectrum (1 KB of uint32_t)
    if (!p.statfile.empty() && !saveSpectrum(p.statfile, spectrum))
        return enErr_statfile_failed;

    // Show results (fixed order, independent of option order on the CLI)
    if (p.show_txt_map)
        printer.printText();

    if (p.show_bin_map)
        printer.printHex();

    if (p.show_size)
        printer.printCount();

    if (p.show_json_out)
        printer.printJson();

    // Done
    return enErr_ok;
}

/// @brief Program entry point.
/// @param argc Number of command line arguments.
/// @param argv Command line arguments.
/// @return EXIT_SUCCESS on success, EXIT_FAILURE on error.
int main(int argc, char *argv[])
{
    try
    {
        ArgsParser cli;

        // No arguments: version + usage (as for -h, but a failure exit code)
        if (argc < 2)
        {
            printVersionAndUsage(cli);
            return EXIT_FAILURE;
        }

        if (!cli.parse(argc, argv))
            return EXIT_FAILURE; // parser already reported the error

        const ArgsParser::Params &p = cli.params();

        // -h/--help and -v/--version work without -srcfile
        if (p.help)
        {
            printVersionAndUsage(cli);
            return EXIT_SUCCESS;
        }
        if (p.version)
        {
            printVersion();
            return EXIT_SUCCESS;
        }

        if (cli.hasUnexpectedArgs())
        {
            std::cerr << "Error: unexpected positional arguments "
                         "(use -srcfile <filename> instead)\n";
            printVersionAndUsage(cli);
            return EXIT_FAILURE;
        }

        if (p.srcfile.empty())
        {
            std::cerr << "Error: -srcfile is required\n";
            printVersionAndUsage(cli);
            return EXIT_FAILURE;
        }

        return runproc(p);
    }
    catch (const std::exception &ex)
    {
        return static_cast<int>(verrmsg(EXIT_FAILURE, std::string("Error: ") + ex.what()));
    }
}
