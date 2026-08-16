#pragma once

#include <string>
#include <vector>

namespace docnew::markdown {

enum class BlockType {
    Heading1, Heading2, Heading3, Heading4, Heading5, Heading6,
    Paragraph,
    ListItem,
    OrderedListItem,
    CodeBlock,
    Table,
    Blockquote,
    Unknown
};

struct Block {
    BlockType type;
    std::string content;
    std::string language;
};

class Parser {
public:
    static std::vector<Block> parse(const std::string& markdown);

    static std::string toHtml(const std::vector<Block>& blocks);

    static std::string stripHtml(const std::string& html);

private:
    static BlockType detectBlockType(const std::string& line, int& headingLevel);
    static std::string trimHeadingMarkers(const std::string& line, int level);
    static std::string parseInline(const std::string& text);
    static std::string escapeHtml(const std::string& text);
};

} // namespace docnew::markdown