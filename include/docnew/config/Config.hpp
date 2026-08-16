#pragma once

#include <string>
#include <optional>
#include <filesystem>

namespace docnew::config {

struct Config {
    std::string title = "Documentation";
    std::string author = "";
    std::string themeColorStart = "#667eea";
    std::string themeColorEnd = "#764ba2";
};

class ConfigLoader {
public:
    static Config load(const std::filesystem::path& configPath);

private:
    static std::string trim(const std::string& s);
    static std::string stripQuotes(const std::string& s);
};

} // namespace docnew::config