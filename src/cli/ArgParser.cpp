#include "docnew/cli/ArgParser.hpp"
#include <iostream>

namespace docnew::cli {

Command ArgParser::parseCommand(std::string_view cmd) {
    if (cmd == "build") return Command::Build;
    if (cmd == "serve") return Command::Serve;
    if (cmd == "init") return Command::Init;
    if (cmd == "help" || cmd == "--help" || cmd == "-h") return Command::Help;
    if (cmd == "version" || cmd == "--version" || cmd == "-v") return Command::Version;
    return Command::Unknown;
}

std::optional<Options> ArgParser::parse(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Error: no command provided. Use 'docnew help' for usage.\n";
        return std::nullopt;
    }

    Options opts;
    opts.command = parseCommand(argv[1]);

    if (opts.command == Command::Unknown) {
        std::cerr << "Error: unknown command '" << argv[1] << "'\n";
        return std::nullopt;
    }

    for (int i = 2; i < argc; ++i) {
        std::string_view arg = argv[i];

        if (arg == "-o" || arg == "--output") {
            if (i + 1 >= argc) {
                std::cerr << "Error: '" << arg << "' requires a value\n";
                return std::nullopt;
            }
            opts.outputPath = argv[++i];
        }
        else if (arg == "--verbose") {
            opts.verbose = true;
        }
        else if (arg == "-p" || arg == "--port") {
            if (i + 1 >= argc) {
                std::cerr << "Error: '" << arg << "' requires a value\n";
                return std::nullopt;
            }
            opts.port = std::stoi(argv[++i]);
        }
        else if (arg == "--title") {
            if (i + 1 >= argc) {
                std::cerr << "Error: '" << arg << "' requires a value\n";
                return std::nullopt;
            }
            opts.title = argv[++i];
        }
        else if (opts.inputPath.empty()) {
            opts.inputPath = arg;
        }
        else {
            std::cerr << "Error: unexpected argument '" << arg << '\n';
            return std::nullopt;
        }
    }
    
    return opts;
}

} // namespace docnew::cli