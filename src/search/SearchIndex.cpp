#include "docnew/search/SearchIndex.hpp"
#include <sstream>

namespace docnew::search {

std::string SearchIndex::escapeJson(const std::string& text) {
    std::string result;
    for (char c : text) {
        switch (c) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    // skip other control characters
                } else {
                    result += c;
                }
        }
    }
    return result;
}

std::string SearchIndex::toJson(const std::vector<SearchEntry>& entries) {
    std::ostringstream json;
    json << "[\n";

    for (size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        json << "  {\"title\": \"" << escapeJson(e.title)
             << "\", \"url\": \"" << escapeJson(e.url)
             << "\", \"content\": \"" << escapeJson(e.content) << "\"}";
        if (i + 1 < entries.size()) json << ",";
        json << "\n";
    }

    json << "]\n";
    return json.str();
}

} // namespace docnew::search