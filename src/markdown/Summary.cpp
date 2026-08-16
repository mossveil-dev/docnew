#include "docnew/markdown/Summary.hpp"
#include <fstream>

namespace docnew::markdown {

namespace {
std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}
}

std::optional<std::vector<SummaryEntry>> Summary::parse(const std::filesystem::path& summaryPath) {
    if (!std::filesystem::exists(summaryPath)) {
        return std::nullopt;
    }

    std::ifstream file(summaryPath, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }

    char bom[3] = {0};
    file.read(bom, 3);
    if (!(static_cast<unsigned char>(bom[0]) == 0xEF &&
          static_cast<unsigned char>(bom[1]) == 0xBB &&
          static_cast<unsigned char>(bom[2]) == 0xBF)) {
        file.seekg(0);
    }

    std::vector<SummaryEntry> entries;
    std::string line;

    while (std::getline(file, line)) {
        std::string trimmed = trim(line);

        if (trimmed.empty() || trimmed[0] != '-') {
            continue;
        }

        size_t titleStart = trimmed.find('[');
        size_t titleEnd = trimmed.find(']', titleStart);
        size_t pathStart = trimmed.find('(', titleEnd);
        size_t pathEnd = trimmed.find(')', pathStart);

        if (titleStart == std::string::npos || titleEnd == std::string::npos ||
            pathStart == std::string::npos || pathEnd == std::string::npos) {
            continue; // malformed line, skip
        }

        std::string title = trimmed.substr(titleStart + 1, titleEnd - titleStart - 1);
        std::string path = trimmed.substr(pathStart + 1, pathEnd - pathStart - 1);

        entries.push_back({title, std::filesystem::path(path)});
    }

    return entries;
}

} // namespace docnew::markdown