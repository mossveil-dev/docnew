#include "docnew/server/HttpServer.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    using socket_t = SOCKET;
    #define CLOSESOCKET closesocket
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <cstring>
    using socket_t = int;
    #define CLOSESOCKET close
#endif

namespace docnew::server {

std::string HttpServer::getMimeType(const std::filesystem::path& path) {
    static const std::unordered_map<std::string, std::string> mimeTypes = {
        {".html", "text/html; charset=utf-8"},
        {".css",  "text/css"},
        {".js",   "application/javascript"},
        {".json", "application/json"},
        {".png",  "image/png"},
        {".jpg",  "image/jpeg"},
        {".svg",  "image/svg+xml"},
    };

    auto ext = path.extension().string();
    auto it = mimeTypes.find(ext);
    return it != mimeTypes.end() ? it->second : "application/octet-stream";
}

void HttpServer::serve(const std::filesystem::path& rootDir, int port) {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    socket_t serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Error: failed to create socket\n";
        return;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));
    
    sockaddr_in address{};
    address.sin_family = AF_INET;
    #ifdef _WIN32
        inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
    #else
        inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
    #endif
    address.sin_port = htons(static_cast<u_short>(port));

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "Error: failed to bind to port " << port << "\n";
        CLOSESOCKET(serverSocket);
        return;
    }

    listen(serverSocket, 10);

    std::cout << "Serving " << rootDir.string() << " at http://localhost:" << port << "\n";
    std::cout << "Press Ctrl+C to stop.\n";

    while (true) {
        socket_t clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket < 0) continue;

        try {
            char buffer[4096] = {0};
            recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

            std::string request(buffer);
            std::istringstream requestStream(request);
            std::string method, requestPath;
            requestStream >> method >> requestPath;

            if (requestPath.empty() || requestPath[0] != '/') {
                CLOSESOCKET(clientSocket);
                continue;
            }

            if (requestPath == "/") requestPath = "/index.html";

            std::filesystem::path filePath = rootDir / requestPath.substr(1);

            std::ostringstream response;

            if (std::filesystem::exists(filePath) && std::filesystem::is_regular_file(filePath)) {
                std::ifstream file(filePath, std::ios::binary);
                std::ostringstream fileContent;
                fileContent << file.rdbuf();
                std::string body = fileContent.str();

                response << "HTTP/1.1 200 OK\r\n"
                        << "Content-Type: " << getMimeType(filePath) << "\r\n"
                        << "Content-Length: " << body.size() << "\r\n"
                        << "Connection: close\r\n\r\n"
                        << body;
            } else {
                std::string body = "<h1>404 Not Found</h1>";
                response << "HTTP/1.1 404 Not Found\r\n"
                        << "Content-Type: text/html\r\n"
                        << "Content-Length: " << body.size() << "\r\n"
                        << "Connection: close\r\n\r\n"
                        << body;
            }

            std::string responseStr = response.str();
            send(clientSocket, responseStr.c_str(), static_cast<int>(responseStr.size()), 0);

        } catch (const std::exception&) {
            // Ignore malformed requests, keep the server running
        }

        CLOSESOCKET(clientSocket);
    }

    CLOSESOCKET(serverSocket);
#ifdef _WIN32
    WSACleanup();
#endif
}

} // namespace docnew::server