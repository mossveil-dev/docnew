#include "docnew/fs/Scanner.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace docnew::fs {

std::vector<MarkdownFile> Scanner::scan(const stdfs::path& inputDir) {
    std::vector<MarkdownFile> result;

    if (!stdfs::exists(inputDir)) {
        throw std::runtime_error("Input directory does not exist: " + inputDir.string());
    }

    if (!stdfs::is_directory(inputDir)) {
        throw std::runtime_error("Input path is not a directory: " + inputDir.string());
    }

    for (const auto& entry : stdfs::recursive_directory_iterator(inputDir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".md") {
            stdfs::path relative = stdfs::relative(entry.path(), inputDir);
            result.push_back({entry.path(), relative});
        }
    }

    return result;
}

std::string Scanner::readFile(const stdfs::path& path) {
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        throw std::runtime_error("Failed to open file: " + path.string());
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void Scanner::writeFile(const stdfs::path& path, const std::string& content) {
    stdfs::path parentDir = path.parent_path();
    if (!parentDir.empty() && !stdfs::exists(parentDir)) {
        stdfs::create_directories(parentDir);
    }

    std::ofstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to write file: " + path.string());
    }

    file << content;
}
    
} // namespace docnew::fs