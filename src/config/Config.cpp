#include "docnew/config/Config.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>

namespace docnew::config {

std::string ConfigLoader::trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string ConfigLoader::stripQuotes(const std::string& s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

Config ConfigLoader::load(const std::filesystem::path& configPath) {
    Config config;

    if (!std::filesystem::exists(configPath)) {
        return config;
    }

    std::ifstream file(configPath);
    if (!file) {
        return config;
    }

    char bom[3] = {0};
    file.read(bom, 3);
    if (!(static_cast<unsigned char>(bom[0]) == 0xEF &&
          static_cast<unsigned char>(bom[1]) == 0xBB &&
          static_cast<unsigned char>(bom[2]) == 0xBF)) {
        file.seekg(0);
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trim(line);

        if (trimmed.empty() || trimmed[0] == '#' || trimmed[0] == '[') {
            continue;
        }

        size_t eqPos = trimmed.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }

        std::string key = trim(trimmed.substr(0, eqPos));
        std::string value = stripQuotes(trim(trimmed.substr(eqPos + 1)));

        if (key == "title") config.title = value;
        else if (key == "author") config.author = value;
        else if (key == "theme_color_start") config.themeColorStart = value;
        else if (key == "theme_color_end") config.themeColorEnd = value;
    }

    return config;
}

} // namespace docnew::config