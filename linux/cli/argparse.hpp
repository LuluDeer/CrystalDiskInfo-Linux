#ifndef CDI_CLI_ARGPARSE_HPP
#define CDI_CLI_ARGPARSE_HPP

// Lightweight, dependency-free argument parser for crystaldiskinfo-cli.
// Supported options (PLAN.md section 6):
//   --all, --disk PATH, --json, --format=table|csv|json, --health-only,
//   --watch[=SECONDS], --version, --help
// Unknown options produce an error; the caller prints usage and exits 2.

#include <charconv>
#include <string>
#include <system_error>

namespace cdi_cli {

enum class OutputFormat { Table, Csv, Json };

struct Options {
    bool all = false;
    bool diskSet = false;
    std::string diskPath;
    bool json = false;
    OutputFormat format = OutputFormat::Table;
    bool formatSet = false;
    bool healthOnly = false;
    bool watch = false;
    int watchSeconds = 2;
    bool version = false;
    bool help = false;
};

enum class ParseResult { Ok, Help, Version, Error };

inline std::string usage(const char* program) {
    const std::string name = (program != nullptr && program[0] != '\0') ? program : "crystaldiskinfo-cli";
    return "Usage: " + name + " [OPTIONS]\n"
           "\n"
           "Options:\n"
           "  --all                 List all detected disks (default)\n"
           "  --disk PATH           Show only the disk at PATH (e.g. /dev/sda)\n"
           "  --json                JSON output; overrides --format\n"
           "  --format=FORMAT       table, csv or json (default: table)\n"
           "  --health-only         Table/CSV columns: path, model, health, temp\n"
           "  --watch[=SECONDS]     Refresh the table every SECONDS (default: 2)\n"
           "  --version             Print version and exit\n"
           "  --help                Print this help and exit\n";
}

namespace detail {

inline bool startsWith(const std::string& text, const std::string& prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

inline bool parsePositiveInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }
    const char* first = text.data();
    const char* last = first + text.size();
    int parsed = 0;
    const auto result = std::from_chars(first, last, parsed, 10);
    if (result.ec != std::errc() || result.ptr != last || parsed <= 0 || parsed > 86400) {
        return false;
    }
    value = parsed;
    return true;
}

inline bool parseFormat(const std::string& text, OutputFormat& format) {
    if (text == "table") {
        format = OutputFormat::Table;
        return true;
    }
    if (text == "csv") {
        format = OutputFormat::Csv;
        return true;
    }
    if (text == "json") {
        format = OutputFormat::Json;
        return true;
    }
    return false;
}

} // namespace detail

inline ParseResult parseArgs(int argc, char* argv[], Options& options, std::string& error) {
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];

        if (argument == "--help") {
            options.help = true;
        } else if (argument == "--version") {
            options.version = true;
        } else if (argument == "--all") {
            options.all = true;
        } else if (argument == "--json") {
            options.json = true;
        } else if (argument == "--health-only") {
            options.healthOnly = true;
        } else if (argument == "--disk") {
            if (index + 1 >= argc || detail::startsWith(argv[index + 1], "--")) {
                error = "--disk requires a PATH argument";
                return ParseResult::Error;
            }
            options.diskPath = argv[++index];
            options.diskSet = true;
        } else if (detail::startsWith(argument, "--disk=")) {
            const std::string path = argument.substr(std::string("--disk=").size());
            if (path.empty()) {
                error = "--disk requires a PATH argument";
                return ParseResult::Error;
            }
            options.diskPath = path;
            options.diskSet = true;
        } else if (argument == "--format") {
            if (index + 1 >= argc || detail::startsWith(argv[index + 1], "--")) {
                error = "--format requires table, csv or json";
                return ParseResult::Error;
            }
            if (!detail::parseFormat(argv[++index], options.format)) {
                error = "invalid format; expected table, csv or json";
                return ParseResult::Error;
            }
            options.formatSet = true;
        } else if (detail::startsWith(argument, "--format=")) {
            const std::string value = argument.substr(std::string("--format=").size());
            if (!detail::parseFormat(value, options.format)) {
                error = "invalid format; expected table, csv or json";
                return ParseResult::Error;
            }
            options.formatSet = true;
        } else if (argument == "--watch") {
            options.watch = true;
            options.watchSeconds = 2;
        } else if (detail::startsWith(argument, "--watch=")) {
            const std::string value = argument.substr(std::string("--watch=").size());
            if (!detail::parsePositiveInt(value, options.watchSeconds)) {
                error = "--watch requires a positive SECONDS value (1..86400)";
                return ParseResult::Error;
            }
            options.watch = true;
        } else {
            error = "unknown option: " + argument;
            return ParseResult::Error;
        }
    }

    // --json always wins over --format, regardless of argument order.
    if (options.json) {
        options.format = OutputFormat::Json;
        options.formatSet = true;
    }

    if (options.help) {
        return ParseResult::Help;
    }
    if (options.version) {
        return ParseResult::Version;
    }
    return ParseResult::Ok;
}

} // namespace cdi_cli

#endif // CDI_CLI_ARGPARSE_HPP
