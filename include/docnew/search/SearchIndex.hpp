#pragma once

#include <string>
#include <vector>

namespace docnew::search {

struct SearchEntry {
    std::string title;
    std::string url;
    std::string content;
};

class SearchIndex {
public:
    static std::string toJson(const std::vector<SearchEntry>& entries);

private:
    static std::string escapeJson(const std::string& text);
};

} // namespace docnew::search