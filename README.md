# docnew

A fast, modern documentation site generator written in C++. Turn a folder of Markdown files into a searchable static website with a single command.

## Features

- **Markdown to HTML** — headings, bold/italic, inline code, links, ordered & unordered lists, tables, blockquotes, and fenced code blocks
- **Syntax highlighting** — powered by highlight.js
- **Automatic sidebar navigation** — generated from your folder structure, or manually ordered via `SUMMARY.md`
- **Full-text search** — client-side, no backend required
- **Local preview server** — `docnew serve` to preview your site before publishing
- **Customizable theme** — set your site title and accent colors via `docnew.toml`

## Installation

### From source

Requires a C++20 compiler, CMake 3.15+, and Ninja.

```bash
git clone https://github.com/mossveil-dev/docnew.git
cd docnew
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Windows installer

After building, run `docnew-init.exe` (found alongside `docnew.exe` in the `build/` folder) to add `docnew` to your PATH.

## Quick Start

```bash
# Create a new documentation project
docnew init my-docs --title "My Project Docs"

# Generate the static site
docnew build my-docs -o output

# Preview it locally
docnew serve output
```

Then open `http://localhost:3000` in your browser.

## Usage

docnew init [path] [--title <title>]
docnew build <input> [-o <output>] [--verbose]
docnew serve <input> [-p <port>]
docnew help
docnew version


## Project Structure

my-docs/
├── docnew.toml # site configuration
├── SUMMARY.md # page order and navigation (optional)
├── index.md
└── chapter1/
└── intro.md


## Configuration (`docnew.toml`)

```toml
title = "My Project Docs"
author = "Your Name"
theme_color_start = "#667eea"
theme_color_end = "#764ba2"
```

## Custom Navigation (`SUMMARY.md`)

By default, pages are ordered alphabetically (with `index.md` first). To control the order and page titles manually, add a `SUMMARY.md`:

```markdown
# Summary

- [Introduction](index.md)
- [Getting Started](chapter1/intro.md)
```

If `SUMMARY.md` is not present, `docnew` falls back to alphabetical ordering automatically.

## Contributing

Contributions are welcome. Feel free to open an issue or submit a pull request.

## License

Licensed under the [Apache License 2.0](LICENSE).
