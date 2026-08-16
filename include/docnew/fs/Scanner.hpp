#pragma once

#include <string>
#include <vector>
#include <filesystem>

namespace docnew::fs {

namespace stdfs = std::filesystem;

struct MarkdownFile {
    stdfs::path fullPath;
    stdfs::path relativePath;
};

class Scanner {
public:
    static std::vector<MarkdownFile> scan(const stdfs::path& inputDir);

    static std::string readFile(const stdfs::path& path);

    static void writeFile(const stdfs::path& path, const std::string& content);
};

} /// namespace docnew::fs