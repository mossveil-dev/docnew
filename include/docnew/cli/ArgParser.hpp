#pragma once

#include <string>
#include <optional>
#include <vector>

namespace docnew::cli {

enum class Command {
    Build,
    Serve,
    Init,
    Help,
    Version,
    Unknown
};

struct Options {
    Command command = Command::Unknown;
    std::string inputPath;
    std::string outputPath = "output";
    bool verbose = false;
    int port = 3000;
    std::string title;
};

class ArgParser {
public:
    static std::optional<Options> parse(int argc, char* argv[]);

private:
    static Command parseCommand(std::string_view cmd);
};

} // namespace docnew::cli