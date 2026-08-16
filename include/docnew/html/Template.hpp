#pragma once

#include <string>

namespace docnew::html {

struct PageData {
    std::string title;
    std::string content;
    std::string sidebar;
    std::string searchIndexHref;
    std::string themeColorStart = "#667eea";
    std::string themeColorEnd = "#764ba2";
};

class Template {
public:
    static std::string render(const PageData& data);

private:
    static std::string defaultCss(const std::string& colotStart, const std::string& colorEnd);

    static std::string searchScript();
};

} // namespace docnew::html