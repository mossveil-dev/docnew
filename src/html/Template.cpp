#include "docnew/html/Template.hpp"
#include <sstream>

namespace docnew::html {

std::string Template::defaultCss(const std::string& colorStart, const std::string& colorEnd) {
    std::string gradient = "linear-gradient(90deg, " + colorStart + " 0%, " + colorEnd + " 100%)";

    std::ostringstream css;
    css << R"(
@import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;600;700&display=swap');

* { box-sizing: border-box; }

body {
    font-family: 'Inter', -apple-system, sans-serif;
    margin: 0;
    color: #1a202c;
    line-height: 1.7;
}

header {
    background: )" << gradient << R"(;
    color: white;
    padding: 20px 40px;
}

header h1 { margin: 0; font-size: 1.4rem; }

.layout { display: flex; }

nav.sidebar {
    width: 240px;
    flex-shrink: 0;
    background: #1a202c;
    min-height: 100vh;
    padding: 24px 0;
}

nav.sidebar a {
    display: block;
    padding: 8px 24px;
    color: #e2e8f0;
    text-decoration: none;
    transition: background 0.2s ease;
}

nav.sidebar a:hover { background: #2d3748; }

nav.sidebar a.active {
    background: )" << gradient << R"(;
    color: white;
    font-weight: 600;
}

.main-content { flex: 1; }

main {
    max-width: 800px;
    margin: 0 auto;
    padding: 40px 30px;
    animation: fadeIn 0.4s ease-in;
}

@keyframes fadeIn {
    from { opacity: 0; transform: translateY(10px); }
    to { opacity: 1; transform: translateY(0); }
}

h1, h2, h3 { color: #1a202c; }

a {
    color: )" << colorStart << R"(;
    text-decoration: none;
    border-bottom: 2px solid transparent;
    transition: border-color 0.2s ease;
}

a:hover { border-bottom-color: )" << colorStart << R"(; }

pre {
    border-radius: 8px;
    overflow-x: auto;
    padding: 0;
}

pre code {
    display: block;
    padding: 16px;
    border-radius: 8px;
    font-size: 0.9em;
}

code {
    background: #f0f0f5;
    padding: 2px 6px;
    border-radius: 4px;
    font-size: 0.9em;
}

.search-box {
    position: relative;
    padding: 0 20px 16px 20px;
}

.search-box input {
    width: 100%;
    padding: 8px 12px;
    border-radius: 6px;
    border: 1px solid #4a5568;
    background: #2d3748;
    color: white;
    font-family: inherit;
    font-size: 0.9rem;
}

.search-box input::placeholder { color: #a0aec0; }

.search-results {
    position: absolute;
    top: 100%;
    left: 20px;
    right: 20px;
    background: white;
    border-radius: 6px;
    box-shadow: 0 8px 24px rgba(0,0,0,0.2);
    max-height: 300px;
    overflow-y: auto;
    z-index: 10;
    display: none;
}

.search-results.visible { display: block; }

.search-results a {
    display: block;
    padding: 10px 14px;
    color: #1a202c;
    border-bottom: 1px solid #eee;
    font-size: 0.9rem;
}

.search-results a:hover { background: #f7fafc; }

.search-results .no-results {
    padding: 10px 14px;
    color: #718096;
    font-size: 0.9rem;
}

table {
    width: 100%;
    border-collapse: collapse;
    margin: 16px 0;
}

th, td {
    text-align: left;
    padding: 10px 14px;
    border: 1px solid #e2e8f0;
}

th {
    background: #f7fafc;
    font-weight: 600;
}

tr:nth-child(even) td {
    background: #fafafa;
}

blockquote {
    margin: 16px 0;
    padding: 4px 20px;
    border-left: 4px solid #667eea;
    background: #f7fafc;
    color: #4a5568;
}

blockquote p {
    margin: 8px 0;
}

ol { padding-left: 24px; }

)";

    return css.str();
}

std::string Template::searchScript() {
    return R"(
<script>
(function() {
    const input = document.getElementById('docnew-search-input');
    const results = document.getElementById('docnew-search-results');
    const indexUrl = document.body.getAttribute('data-search-index');
    let searchData = null;

    async function loadIndex() {
        if (searchData) return searchData;
        const res = await fetch(indexUrl);
        searchData = await res.json();
        return searchData;
    }

    input.addEventListener('input', async () => {
        const query = input.value.trim().toLowerCase();
        if (query.length < 2) {
            results.classList.remove('visible');
            results.innerHTML = '';
            return;
        }

        const data = await loadIndex();
        const matches = data.filter(item =>
            item.title.toLowerCase().includes(query) ||
            item.content.toLowerCase().includes(query)
        ).slice(0, 8);

        if (matches.length === 0) {
            results.innerHTML = '<div class="no-results">No results found</div>';
        } else {
            results.innerHTML = matches.map(item =>
                `<a href="${item.url}">${item.title}</a>`
            ).join('');
        }

        results.classList.add('visible');
    });

    document.addEventListener('click', (e) => {
        if (!results.contains(e.target) && e.target !== input) {
            results.classList.remove('visible');
        }
    });
})();
</script>
)";
}

std::string Template::render(const PageData& data) {
    std::ostringstream html;

    html << "<!DOCTYPE html>\n"
        << "<html lang=\"en\">\n"
        << "<head>\n"
        << "  <meta charset=\"UTF-8\">\n"
        << "  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
        << "  <title>" << data.title << "</title>\n"
        << "  <style>" << defaultCss(data.themeColorStart, data.themeColorEnd) << "</style>\n"
        << "  <link rel=\"stylesheet\" href=\"https://cdnjs.cloudflare.com/ajax/libs/highlight.js/11.9.0/styles/github.min.css\">\n"
        << "</head>\n"
         << "<body data-search-index=\"" << data.searchIndexHref << "\">\n"
         << "  <div class=\"layout\">\n"
         << "    <nav class=\"sidebar\">\n"
         << "      <div class=\"search-box\">\n"
         << "        <input type=\"text\" id=\"docnew-search-input\" placeholder=\"Search docs...\">\n"
         << "        <div class=\"search-results\" id=\"docnew-search-results\"></div>\n"
         << "      </div>\n"
         << data.sidebar
         << "    </nav>\n"
         << "    <div class=\"main-content\">\n"
         << "      <header><h1>" << data.title << "</h1></header>\n"
         << "      <main>\n"
         << data.content
         << "      </main>\n"
         << "    </div>\n"
         << "  </div>\n"
         << "  <script src=\"https://cdnjs.cloudflare.com/ajax/libs/highlight.js/11.9.0/highlight.min.js\"></script>\n"
         << "  <script>hljs.highlightAll();</script>\n"
         << searchScript()
         << "</body>\n"
         << "</html>\n";

    return html.str();
}

} // namespace docnew::html