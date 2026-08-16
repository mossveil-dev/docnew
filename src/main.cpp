#include <iostream>
#include "docnew/cli/ArgParser.hpp"
#include "docnew/markdown/Parser.hpp"
#include "docnew/fs/Scanner.hpp"
#include "docnew/html/Template.hpp"
#include "docnew/config/Config.hpp"
#include "docnew/server/HttpServer.hpp"
#include "docnew/markdown/Summary.hpp"
#include "docnew/search/SearchIndex.hpp"
#include <unordered_map>
#include <algorithm>

using namespace docnew::cli;

void printHelp() {
    std::cout << "docnew - Documentation Generator\n\n"
              << "Usage:\n"
              << "  docnew init [path] [--title <title>]\n"
              << "  docnew build <input> [-o <output>] [--verbose]\n"
              << "  docnew serve <input> [-p <port>]\n"
              << "  docnew help\n"
              << "  docnew version\n";
}

int main(int argc, char* argv[]) {
    auto opts = ArgParser::parse(argc, argv);

    if (!opts) {
        printHelp();
        return 1;
    }

    switch (opts->command) {
        case Command::Help:
            printHelp();
            break;
        case Command::Version:
            std::cout << "docnew v0.1.0\n";
            break;
        case Command::Build: {
            std::cout << "Build command:\n"
                    << "  Input:  " << opts->inputPath << "\n"
                    << "  Output: " << opts->outputPath << "\n"
                    << "  Verbose: " << (opts->verbose ? "true" : "false") << "\n\n";

            try {
                auto configPath = std::filesystem::path(opts->inputPath) / "docnew.toml";
                auto config = docnew::config::ConfigLoader::load(configPath);

                if (opts->verbose) {
                    std::cout << "Config loaded - title: \"" << config.title << "\"\n";
                }

                auto allFiles = docnew::fs::Scanner::scan(opts->inputPath);

                if (allFiles.empty()) {
                    std::cout << "No markdown (.md) files found in " << opts->inputPath << "\n";
                    break;
                }

                std::unordered_map<std::string, docnew::fs::MarkdownFile> fileByPath;
                for (const auto& f : allFiles) {
                    fileByPath[f.relativePath.generic_string()] = f;
                }

                struct OrderedPage {
                    docnew::fs::MarkdownFile file;
                    std::string customTitle; // empty means "use filename as title"
                };

                std::vector<OrderedPage> pages;

                auto summaryPath = std::filesystem::path(opts->inputPath) / "SUMMARY.md";
                auto summary = docnew::markdown::Summary::parse(summaryPath);

                if (summary.has_value()) {
                    if (opts->verbose) {
                        std::cout << "Using SUMMARY.md for page order (" << summary->size() << " entries)\n";
                    }

                    for (const auto& entry : *summary) {
                        std::string key = entry.path.generic_string();
                        auto it = fileByPath.find(key);
                        if (it == fileByPath.end()) {
                            std::cerr << "Warning: SUMMARY.md references a file that doesn't exist: " << key << "\n";
                            continue;
                        }
                        pages.push_back({it->second, entry.title});
                    }
                } else {
                    if (opts->verbose) {
                        std::cout << "No SUMMARY.md found, falling back to alphabetical order\n";
                    }

                    std::vector<docnew::fs::MarkdownFile> sorted = allFiles;
                    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
                        bool aIsIndex = a.relativePath.stem() == "index";
                        bool bIsIndex = b.relativePath.stem() == "index";
                        if (aIsIndex != bIsIndex) return aIsIndex; // index always comes first
                        return a.relativePath.string() < b.relativePath.string();
                    });

                    for (const auto& f : sorted) {
                        pages.push_back({f, ""});
                    }
                }

                std::cout << "Found " << pages.size() << " page(s) to build:\n";

                std::vector<std::filesystem::path> outputRelativePaths;
                for (const auto& page : pages) {
                    auto rel = page.file.relativePath;
                    rel.replace_extension(".html");
                    outputRelativePaths.push_back(rel);
                }

                std::vector<docnew::search::SearchEntry> searchEntries;

                for (size_t idx = 0; idx < pages.size(); ++idx) {
                    const auto& page = pages[idx];

                    if (opts->verbose) {
                        std::cout << "  Processing: " << page.file.relativePath.string() << "\n";
                    }

                    std::string markdown = docnew::fs::Scanner::readFile(page.file.fullPath);
                    auto blocks = docnew::markdown::Parser::parse(markdown);
                    std::string bodyContent = docnew::markdown::Parser::toHtml(blocks);

                    const auto& currentRel = outputRelativePaths[idx];
                    std::filesystem::path currentDir = currentRel.parent_path();

                    std::ostringstream sidebar;
                    for (size_t j = 0; j < outputRelativePaths.size(); ++j) {
                        std::filesystem::path linkPath = currentDir.empty()
                            ? outputRelativePaths[j]
                            : std::filesystem::relative(outputRelativePaths[j], currentDir);

                        std::string label = !pages[j].customTitle.empty()
                            ? pages[j].customTitle
                            : outputRelativePaths[j].stem().string();

                        std::string cssClass = (j == idx) ? " class=\"active\"" : "";
                        std::string href = linkPath.generic_string();

                        sidebar << "      <a href=\"" << href << "\"" << cssClass << ">" << label << "</a>\n";
                    }

                    std::filesystem::path searchIndexRelPath = currentDir.empty()
                        ? std::filesystem::path("search-index.json")
                        : std::filesystem::relative("search-index.json", currentDir);
                    std::string searchIndexHref = searchIndexRelPath.generic_string();

                    docnew::html::PageData pageData;
                    pageData.title = !page.customTitle.empty()
                        ? page.customTitle
                        : page.file.relativePath.stem().string();
                    pageData.content = bodyContent;
                    pageData.sidebar = sidebar.str();
                    pageData.themeColorStart = config.themeColorStart;
                    pageData.themeColorEnd = config.themeColorEnd;
                    pageData.searchIndexHref = searchIndexHref;

                    std::string html = docnew::html::Template::render(pageData);

                    auto outputPath = std::filesystem::path(opts->outputPath) / currentRel;
                    docnew::fs::Scanner::writeFile(outputPath, html);

                    docnew::search::SearchEntry entry;
                    entry.title = pageData.title;
                    entry.url = "/" + currentRel.generic_string();
                    entry.content = docnew::markdown::Parser::stripHtml(bodyContent);
                    searchEntries.push_back(entry);

                    std::cout << "  " << page.file.relativePath.string() << " -> " << outputPath.string() << "\n";
                }

                std::string indexJson = docnew::search::SearchIndex::toJson(searchEntries);
                auto indexPath = std::filesystem::path(opts->outputPath) / "search-index.json";
                docnew::fs::Scanner::writeFile(indexPath, indexJson);

                if (opts->verbose) {
                    std::cout << "Search index written: " << indexPath.string() << "\n";
                }

                std::cout << "\nBuild complete. " << pages.size() << " file(s) generated successfully.\n";

            } catch (const std::exception& e) {
                std::cerr << "Error: " << e.what() << "\n";
                return 1;
            }

            break;
        }
        case Command::Serve:
            docnew::server::HttpServer::serve(opts->inputPath, opts->port);
            break;
        case Command::Init: {
            std::filesystem::path targetDir = opts->inputPath.empty() ? "." : opts->inputPath;

            auto configCheckPath = targetDir / "docnew.toml";
            if (std::filesystem::exists(configCheckPath)) {
                std::cerr << "Error: a docnew.toml already exists in " << targetDir.string()
                        << ". Refusing to overwrite an existing project.\n";
                return 1;
            }

            std::string title = opts->title;
            if (title.empty()) {
                std::cout << "Project title (leave empty for \"My Documentation\"): ";
                std::getline(std::cin, title);
                if (title.empty()) {
                    title = "My Documentation";
                }
            }

            std::filesystem::create_directories(targetDir);

            std::ostringstream tomlContent;
            tomlContent << "title = \"" << title << "\"\n"
                        << "author = \"\"\n"
                        << "theme_color_start = \"#667eea\"\n"
                        << "theme_color_end = \"#764ba2\"\n";
            docnew::fs::Scanner::writeFile(targetDir / "docnew.toml", tomlContent.str());

            std::string summaryContent =
                "# Summary\n"
                "\n"
                "- [Introduction](index.md)\n";
            docnew::fs::Scanner::writeFile(targetDir / "SUMMARY.md", summaryContent);

            std::ostringstream indexContent;
            indexContent << "# " << title << "\n"
                        << "\n"
                        << "Welcome to your new documentation site, generated with docnew.\n"
                        << "\n"
                        << "## Getting Started\n"
                        << "\n"
                        << "Edit this page by opening `index.md`. Add new pages by creating more `.md` files "
                        << "and listing them in `SUMMARY.md`.\n"
                        << "\n"
                        << "Run the following commands to preview your site:\n"
                        << "\n"
                        << "```bash\n"
                        << "docnew build .\n"
                        << "docnew serve output\n"
                        << "```\n";
            docnew::fs::Scanner::writeFile(targetDir / "index.md", indexContent.str());

            std::cout << "\nInitialized a new docnew project in " << targetDir.string() << "\n\n"
                    << "  docnew.toml   - site configuration\n"
                    << "  SUMMARY.md    - page order and navigation\n"
                    << "  index.md      - your first page\n\n"
                    << "Next steps:\n"
                    << "  docnew build " << targetDir.string() << "\n"
                    << "  docnew serve output\n";

            break;
        }
        default:
            printHelp();
            return 1;
    }
    return 0;
} 