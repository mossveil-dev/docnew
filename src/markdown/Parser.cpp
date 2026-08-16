#include "docnew/markdown/Parser.hpp"
#include <sstream>
#include <cctype>

namespace docnew::markdown {

std::string Parser::escapeHtml(const std::string& text) {
    std::string result;
    for (char c : text) {
        switch (c) {
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '&': result += "&amp;"; break;
            default: result += c;
        }
    }
    return result;
}

BlockType Parser::detectBlockType(const std::string& line, int& headingLevel) {
    headingLevel = 0;

    size_t i = 0;
    while (i < line.size() && line[i] == '#') {
        ++i;
    }

    if (i > 0 && i <= 6 && i < line.size() && line[i] == ' ') {
        headingLevel = static_cast<int>(i);
        switch (headingLevel) {
            case 1: return BlockType::Heading1;
            case 2: return BlockType::Heading2;
            case 3: return BlockType::Heading3;
            case 4: return BlockType::Heading4;
            case 5: return BlockType::Heading5;
            case 6: return BlockType::Heading6;
        }
    }

    if (line.find_first_not_of(" \t\r") == std::string::npos) {
        return BlockType::Unknown;
    }

    size_t firstNonSpace = line.find_first_not_of(" \t");
    if (firstNonSpace != std::string::npos) {
        if (line.substr(firstNonSpace, 2) == "> ") {
            return BlockType::Blockquote;
        }

        size_t digitEnd = firstNonSpace;
        while (digitEnd < line.size() && std::isdigit(static_cast<unsigned char>(line[digitEnd]))) {
            ++digitEnd;
        }
        if (digitEnd > firstNonSpace &&
            digitEnd + 1 < line.size() &&
            line[digitEnd] == '.' &&
            line[digitEnd + 1] == ' ') {
            return BlockType::OrderedListItem;
        }

        if (line.substr(firstNonSpace, 2) == "- " || line.substr(firstNonSpace, 2) == "* ") {
            return BlockType::ListItem;
        }
    }

    return BlockType::Paragraph;
}

std::string Parser::trimHeadingMarkers(const std::string& line, int level) {
    return line.substr(level + 1);
}

namespace {
    bool getlineStripped(std::istream& stream, std::string& line) {
        if (!std::getline(stream, line)) return false;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        return true;
    }

    bool isTableRow(const std::string& line) {
        std::string trimmed = line;
        size_t start = trimmed.find_first_not_of(" \t");
        if (start == std::string::npos) return false;
        return trimmed[start] == '|';
    }

    bool isTableSeparator(const std::string& line) {
        for (char c : line) {
            if (c != '|' && c != '-' && c != ':' && c != ' ' && c != '\t') {
                return false;
            }
        }
        return line.find('-') != std::string::npos;
    }

    std::vector<std::string> splitTableRow(const std::string& line) {
        std::vector<std::string> cells;
        std::string trimmed = line;
        size_t start = trimmed.find_first_not_of(" \t");
        size_t end = trimmed.find_last_not_of(" \t");
        if (start == std::string::npos) return cells;
        trimmed = trimmed.substr(start, end - start + 1);

        if (!trimmed.empty() && trimmed.front() == '|') trimmed = trimmed.substr(1);
        if (!trimmed.empty() && trimmed.back() == '|') trimmed.pop_back();

        std::istringstream ss(trimmed);
        std::string cell;
        while (std::getline(ss, cell, '|')) {
            size_t cStart = cell.find_first_not_of(" \t");
            size_t cEnd = cell.find_last_not_of(" \t");
            if (cStart == std::string::npos) {
                cells.push_back("");
            } else {
                cells.push_back(cell.substr(cStart, cEnd - cStart + 1));
            }
        }
        return cells;
    }
}

std::vector<Block> Parser::parse(const std::string& markdown) {
    std::vector<Block> blocks;
    std::istringstream stream(markdown);
    std::string line;

    while (getlineStripped(stream, line)) {
        if (line.substr(0, 3) == "```") {
            std::string language = line.substr(3);
            std::string codeContent;
            std::string codeLine;

            while (getlineStripped(stream, codeLine)) {
                if (codeLine.substr(0, 3) == "```") break;
                codeContent += codeLine + "\n";
            }

            blocks.push_back({BlockType::CodeBlock, codeContent, language});
            continue;
        }

        if (isTableRow(line)) {
            std::streampos posBeforePeek = stream.tellg();
            std::string nextLine;

            if (getlineStripped(stream, nextLine) && isTableSeparator(nextLine)) {
                std::string tableContent = line + "\n";

                std::streampos posBeforeDataPeek = stream.tellg();
                std::string dataLine;
                while (getlineStripped(stream, dataLine)) {
                    if (!isTableRow(dataLine)) {
                        stream.seekg(posBeforeDataPeek);
                        break;
                    }
                    tableContent += dataLine + "\n";
                    posBeforeDataPeek = stream.tellg();
                }

                blocks.push_back({BlockType::Table, tableContent, ""});
                continue;
            } else {
                stream.seekg(posBeforePeek);
            }
        }

        int headingLevel = 0;
        BlockType type = detectBlockType(line, headingLevel);

        if (type == BlockType::Unknown) {
            continue;
        }

        if (type == BlockType::Heading1 || type == BlockType::Heading2 ||
            type == BlockType::Heading3 || type == BlockType::Heading4 ||
            type == BlockType::Heading5 || type == BlockType::Heading6) {
            std::string content = trimHeadingMarkers(line, headingLevel);
            blocks.push_back({type, content, ""});
        }
        else if (type == BlockType::Blockquote) {
            size_t firstNonSpace = line.find_first_not_of(" \t");
            std::string content = line.substr(firstNonSpace + 2);
            blocks.push_back({BlockType::Blockquote, content, ""});
        }
        else if (type == BlockType::OrderedListItem) {
            size_t firstNonSpace = line.find_first_not_of(" \t");
            size_t digitEnd = firstNonSpace;
            while (digitEnd < line.size() && std::isdigit(static_cast<unsigned char>(line[digitEnd]))) {
                ++digitEnd;
            }
            std::string content = line.substr(digitEnd + 2);
            blocks.push_back({BlockType::OrderedListItem, content, ""});
        }
        else if (type == BlockType::ListItem) {
            size_t firstNonSpace = line.find_first_not_of(" \t");
            std::string content = line.substr(firstNonSpace + 2);
            blocks.push_back({BlockType::ListItem, content, ""});
        }
        else {
            blocks.push_back({BlockType::Paragraph, line, ""});
        }
    }

    return blocks;
}

std::string Parser::parseInline(const std::string& text) {
    std::string result;
    size_t i = 0;
    size_t len = text.size();

    while (i < len) {
        if (i + 1 < len && text[i] == '*' && text[i + 1] == '*') {
            size_t closeIdx = text.find("**", i + 2);
            if (closeIdx != std::string::npos) {
                result += "<strong>" + text.substr(i + 2, closeIdx - (i + 2)) + "</strong>";
                i = closeIdx + 2;
                continue;
            }
        }

        if (text[i] == '`') {
            size_t closeIdx = text.find('`', i + 1);
            if (closeIdx != std::string::npos) {
                result += "<code>" + text.substr(i + 1, closeIdx - (i + 1)) + "</code>";
                i = closeIdx + 1;
                continue;
            }
        }

        if (text[i] == '*') {
            size_t closeIdx = text.find('*', i + 1);
            if (closeIdx != std::string::npos) {
                result += "<em>" + text.substr(i + 1, closeIdx - (i + 1)) + "</em>";
                i = closeIdx + 1;
                continue;
            }
        }

        if (text[i] == '[') {
            size_t textEnd = text.find(']', i + 1);
            if (textEnd != std::string::npos && textEnd + 1 < len && text[textEnd + 1] == '(') {
                size_t urlEnd = text.find(')', textEnd + 2);
                if (urlEnd != std::string::npos) {
                    std::string linkText = text.substr(i + 1, textEnd - (i + 1));
                    std::string url = text.substr(textEnd + 2, urlEnd - (textEnd + 2));
                    result += "<a href=\"" + url + "\">" + linkText + "</a>";
                    i = urlEnd + 1;
                    continue;
                }
            }
        }

        result += text[i];
        ++i;
    }

    return result;
}

std::string Parser::toHtml(const std::vector<Block>& blocks) {
    std::ostringstream html;
    bool inList = false;
    bool inOrderedList = false;
    bool inQuote = false;

    for (size_t idx = 0; idx < blocks.size(); ++idx) {
        const auto& block = blocks[idx];

        if (block.type == BlockType::ListItem && !inList) {
            html << "<ul>\n";
            inList = true;
        }
        if (block.type != BlockType::ListItem && inList) {
            html << "</ul>\n";
            inList = false;
        }

        if (block.type == BlockType::OrderedListItem && !inOrderedList) {
            html << "<ol>\n";
            inOrderedList = true;
        }
        if (block.type != BlockType::OrderedListItem && inOrderedList) {
            html << "</ol>\n";
            inOrderedList = false;
        }

        if (block.type == BlockType::Blockquote && !inQuote) {
            html << "<blockquote>\n";
            inQuote = true;
        }
        if (block.type != BlockType::Blockquote && inQuote) {
            html << "</blockquote>\n";
            inQuote = false;
        }

        switch (block.type) {
            case BlockType::Heading1: html << "<h1>" << parseInline(block.content) << "</h1>\n"; break;
            case BlockType::Heading2: html << "<h2>" << parseInline(block.content) << "</h2>\n"; break;
            case BlockType::Heading3: html << "<h3>" << parseInline(block.content) << "</h3>\n"; break;
            case BlockType::Heading4: html << "<h4>" << parseInline(block.content) << "</h4>\n"; break;
            case BlockType::Heading5: html << "<h5>" << parseInline(block.content) << "</h5>\n"; break;
            case BlockType::Heading6: html << "<h6>" << parseInline(block.content) << "</h6>\n"; break;
            case BlockType::Paragraph: html << "<p>" << parseInline(block.content) << "</p>\n"; break;
            case BlockType::ListItem: html << "  <li>" << parseInline(block.content) << "</li>\n"; break;
            case BlockType::OrderedListItem: html << "  <li>" << parseInline(block.content) << "</li>\n"; break;
            case BlockType::Blockquote: html << "  <p>" << parseInline(block.content) << "</p>\n"; break;
            case BlockType::Table: {
                std::istringstream tableStream(block.content);
                std::string row;
                bool isFirstRow = true;

                html << "<table>\n";

                while (std::getline(tableStream, row)) {
                    auto cells = splitTableRow(row);
                    std::string tag = isFirstRow ? "th" : "td";

                    html << "  <tr>\n";
                    for (const auto& cell : cells) {
                        html << "    <" << tag << ">" << parseInline(cell) << "</" << tag << ">\n";
                    }
                    html << "  </tr>\n";

                    isFirstRow = false;
                }

                html << "</table>\n";
                break;
            }
            case BlockType::CodeBlock: {
                std::string cls = block.language.empty() ? "" : " class=\"language-" + block.language + "\"";
                html << "<pre><code" << cls << ">" << escapeHtml(block.content) << "</code></pre>\n";
                break;
            }
            default: break;
        }
    }

    if (inList) html << "</ul>\n";
    if (inOrderedList) html << "</ol>\n";
    if (inQuote) html << "</blockquote>\n";

    return html.str();
}

std::string Parser::stripHtml(const std::string& html) {
    std::string result;
    bool insideTag = false;

    for (char c : html) {
        if (c == '<') { insideTag = true; continue; }
        if (c == '>') { insideTag = false; continue; }
        if (!insideTag) result += c;
    }

    return result;
}

} // namespace docnew::markdown