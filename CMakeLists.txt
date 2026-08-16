cmake_minimum_required(VERSION 3.15)
project(docnew VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(docnew
    src/main.cpp
    src/cli/ArgParser.cpp
    src/markdown/Parser.cpp
    src/markdown/Summary.cpp
    src/fs/Scanner.cpp
    src/html/Template.cpp
    src/config/Config.cpp
    src/server/HttpServer.cpp
    src/search/SearchIndex.cpp
)

if(WIN32)
    add_executable(docnew-init src/docnew-init/DocnewInit.cpp)
    target_link_libraries(docnew-init PRIVATE shell32)
endif()

if(WIN32)
    target_link_libraries(docnew PRIVATE ws2_32)
endif()

target_include_directories(docnew PRIVATE include)