#include <cdi/cdi.hpp>
#include <cdi/version.hpp>

#include "argparse.hpp"
#include "formatters.hpp"

#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>
#include <utility>
#include <vector>

namespace {

volatile std::sig_atomic_t g_interrupted = 0;

void handleSigint(int) {
    g_interrupted = 1;
}

std::vector<cdi::SmartData> collectDisks(const cdi_cli::Options& options) {
    std::vector<cdi::SmartData> disks = cdi::collectAll();
    if (!options.diskSet) {
        return disks;
    }

    std::vector<cdi::SmartData> filtered;
    for (cdi::SmartData& disk : disks) {
        if (disk.device.path == options.diskPath) {
            filtered.push_back(std::move(disk));
        }
    }
    return filtered;
}

void printOnce(const std::vector<cdi::SmartData>& disks, const cdi_cli::Options& options) {
    switch (options.format) {
    case cdi_cli::OutputFormat::Csv:
        std::cout << cdi_cli::formatCsv(disks, options.healthOnly);
        break;
    case cdi_cli::OutputFormat::Json:
        std::cout << cdi_cli::formatJson(disks);
        break;
    case cdi_cli::OutputFormat::Table:
    default:
        std::cout << cdi_cli::formatTable(disks, options.healthOnly);
        break;
    }
}

} // namespace

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);

    cdi_cli::Options options;
    std::string error;
    const cdi_cli::ParseResult parseResult = cdi_cli::parseArgs(argc, argv, options, error);

    if (parseResult == cdi_cli::ParseResult::Error) {
        std::cerr << error << '\n' << cdi_cli::usage(argv[0]);
        return 2;
    }
    if (parseResult == cdi_cli::ParseResult::Help) {
        std::cout << cdi_cli::usage(argv[0]);
        return 0;
    }
    if (parseResult == cdi_cli::ParseResult::Version) {
        std::cout << "crystaldiskinfo-cli " << CDI_VERSION_STRING << '\n';
        return 0;
    }

    // --watch is a live table monitor: ANSI clear-screen, no ncurses,
    // and --json/--format are intentionally ignored in this mode.
    if (options.watch) {
        std::signal(SIGINT, handleSigint);
        while (g_interrupted == 0) {
            const std::vector<cdi::SmartData> disks = collectDisks(options);
            std::cout << "\033[2J\033[H";
            std::cout << cdi_cli::formatTable(disks, options.healthOnly);
            std::cout.flush();

            const int totalMilliseconds = options.watchSeconds * 1000;
            for (int elapsed = 0; elapsed < totalMilliseconds && g_interrupted == 0; elapsed += 100) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
        std::cout << '\n';
        return 0;
    }

    printOnce(collectDisks(options), options);
    return 0;
}
