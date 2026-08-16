#pragma once

#include <string>
#include <vector>
#include <optional>
#include <filesystem>

namespace docnew::markdown {

struct SummaryEntry {
    std::string title;
    std::filesystem::path path;
};

class Summary {
public:
    static std::optional<std::vector<SummaryEntry>> parse(const std::filesystem::path& summaryPath);
};

} // namespace docnew::markdown