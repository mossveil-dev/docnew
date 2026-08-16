#pragma once

#include <string>
#include <filesystem>

namespace docnew::server {

class HttpServer {
public:
    static void serve(const std::filesystem::path& rootDir, int port);

private:
    static std::string getMimeType(const std::filesystem::path& path);
};

} // namespace docnew::server