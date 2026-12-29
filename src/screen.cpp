#include "screen.h"

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <streambuf>
#include <vector>

#ifdef _WIN32
#include <io.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace {

struct Cell {
    std::string codes;  // color codes in front of the character
    std::string glyph;
    int width = 0;
};

struct Line {
    std::vector<Cell> cells;
    std::string tail;  // color codes after the last character

    int width() const {
        int sum = 0;
        for (const Cell& c : cells) sum += c.width;
        return sum;
    }
};

int glyphWidth(unsigned long cp) {
    if (cp < 0x20 || cp == 0x7f) return 0;
    if (cp >= 0x1F300 && cp <= 0x1FAFF) return 2;
    if (cp == 0x26A1 || cp == 0x2728 || cp == 0x26FD) return 2;
    return 1;
}

Line parse(const std::string& text) {
    Line line;
    std::string codes;
    for (size_t i = 0; i < text.size();) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == 0x1b && i + 1 < text.size() && text[i + 1] == '[') {
            size_t end = i + 2;
            while (end < text.size() && (text[end] < '@' || text[end] > '~')) ++end;
            codes += text.substr(i, end + 1 - i);
            i = end + 1;
            continue;
        }
        size_t length = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        std::string glyph = text.substr(i, length);
        i += length;
        unsigned long cp = length == 1 ? c : c & (0xFFu >> (length + 1));
        for (size_t k = 1; k < glyph.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(glyph[k]) & 0x3F);
        if (cp == 0xFE0F && !line.cells.empty()) {
            // asks for the emoji look; most terminals then use two cells
            line.cells.back().glyph += glyph;
            line.cells.back().width = 2;
            continue;
        }
        line.cells.push_back({codes, glyph, glyphWidth(cp)});
        codes.clear();
    }
    line.tail = codes;
    return line;
}

std::string print(const std::vector<Cell>& cells, size_t from, size_t to) {
    std::string out;
    for (size_t i = from; i < to; ++i) out += cells[i].codes + cells[i].glyph;
    return out;
}

bool isSide(const std::string& g) { return g == "\xe2\x95\x91" || g == "\xe2\x94\x82"; }        // ║ │
bool isTop(const std::string& g) { return g == "\xe2\x95\x94" || g == "\xe2\x95\xad"; }         // ╔ ╭
bool isSection(const std::string& g) { return g == "\xe2\x95\xa0"; }                            // ╠

// Terminals disagree about the width of some symbols, so the right edge is
// placed by column, not by counting
std::string closeBox(Line line, int box) {
    Cell side = line.cells.front();
    if (line.cells.size() > 1 && line.cells.back().glyph == side.glyph) line.cells.pop_back();
    while (line.cells.size() > 1 && line.width() > box - 1 && line.cells.back().glyph == " ") line.cells.pop_back();
    std::string out = print(line.cells, 0, line.cells.size()) + "\033[0m";
    if (line.width() < box - 1) out += std::string(static_cast<size_t>(box - 1 - line.width()), ' ');
    if (line.width() <= box - 1) out += "\033[" + std::to_string(box) + "G";
    return out + side.codes + side.glyph + "\033[0m";
}

std::string wrap(const Line& line, int columns) {
    std::string out;
    size_t start = 0;
    size_t space = 0;
    int used = 0;
    for (size_t i = 0; i < line.cells.size(); ++i) {
        const Cell& cell = line.cells[i];
        if (used + cell.width > columns && cell.glyph != " " && space > start) {
            out += print(line.cells, start, space) + line.cells[space].codes + "\n";
            start = space + 1;
            used = 0;
            for (size_t k = start; k < i; ++k) used += line.cells[k].width;
        }
        if (cell.glyph == " ") space = i;
        used += cell.width;
    }
    return out + print(line.cells, start, line.cells.size()) + line.tail;
}

void windowSize(int& columns, int& rows, bool& terminal) {
    columns = 100;
    rows = 30;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    terminal = GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info) != 0;
    if (terminal) {
        columns = info.srWindow.Right - info.srWindow.Left + 1;
        rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
    terminal = terminal && _isatty(_fileno(stdin));
#else
    winsize size{};
    terminal = isatty(STDOUT_FILENO) && isatty(STDIN_FILENO);
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0 && size.ws_row > 0) {
        columns = size.ws_col;
        rows = size.ws_row;
    }
#endif
}

class Filter : public std::streambuf {
public:
    explicit Filter(std::streambuf* to) : out(to) {}
    bool whole = false;

protected:
    int_type overflow(int_type c) override {
        if (c != traits_type::eof()) text += static_cast<char>(c);
        return c;
    }
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        text.append(s, static_cast<size_t>(n));
        return n;
    }
    int sync() override {
        if (!text.empty() && text.back() == '\a') {
            // the bell rings with the rest of the turn, so that it stays in one piece
            text.pop_back();
            bells += '\a';
            return 0;
        }
        std::string rest = std::move(text);
        text.clear();
        int columns, rows;
        bool terminal;
        windowSize(columns, rows, terminal);
        rest = Screen::layout(rest, columns);
        if (terminal && whole) {
            std::string all = Screen::squeeze(rest, rows);
            size_t box = rest.find("\xe2\x95\x94");  // ╔
            box = box == std::string::npos ? 0 : rest.rfind('\n', box) + 1;
            if (Screen::pageBreak(all, rows - 1) == all.size() || box == 0) {
                rest = all;
            } else {
                // too much happened at once: first the news, then the dashboard
                std::string news = rest.substr(0, box);
                rest = Screen::squeeze(rest.substr(box), rows);
                while (news.size() > 1 && news[news.size() - 2] == '\n') news.pop_back();
                if (!pages(news, rows) || !pause(news)) terminal = false;
            }
        } else if (terminal && !pages(rest, rows)) {
            terminal = false;
        }
        whole = false;
        put(bells + rest);
        bells.clear();
        return 0;
    }

private:
    // Shows full pages until the rest fits in the window; false at the end of input
    bool pages(std::string& rest, int rows) {
        while (rows > 3) {
            size_t cut = Screen::pageBreak(rest, rows - 1);
            if (cut == rest.size()) break;
            bool open = pause(rest.substr(0, cut));
            rest.erase(0, cut);
            if (!open) return false;
        }
        return true;
    }
    bool pause(const std::string& page) {
        put(page + "\033[2mPress Enter for more...\033[0m");
        std::string enter;
        std::ostream* tied = std::cin.tie(nullptr);
        bool open = static_cast<bool>(std::getline(std::cin, enter));
        std::cin.tie(tied);
        return open;
    }
    void put(const std::string& s) {
        out->sputn(s.data(), static_cast<std::streamsize>(s.size()));
        out->pubsync();
    }
    std::streambuf* out;
    std::string text;
    std::string bells;
};

Filter* filter = nullptr;
std::streambuf* original = nullptr;
#ifdef _WIN32
UINT oldCodePage = 0;
DWORD oldMode = 0;
bool haveMode = false;
#endif

} // namespace

int Screen::width(const std::string& text) { return parse(text).width(); }

std::string Screen::layout(const std::string& text, int columns) {
    std::string out;
    int box = 0;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        bool last = end == std::string::npos;
        Line line = parse(text.substr(at, last ? end : end - at));
        std::string first = line.cells.empty() ? "" : line.cells.front().glyph;
        if (isTop(first)) box = line.width();
        out += isSide(first) && box > 1 ? closeBox(line, box) : wrap(line, columns);
        if (last) break;
        out += '\n';
        at = end + 1;
    }
    return out;
}

size_t Screen::pageBreak(const std::string& text, int rows) {
    size_t at = 0;
    size_t section = 0;
    size_t full = 0;
    for (int row = 0; at < text.size(); ++row) {
        if (row == rows) full = at;
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size() - 1;
        // the last row may hold a prompt, so one more than `rows` still fits
        if (row > rows) return section ? section : full;
        Line line = parse(text.substr(at, end - at));
        if (row > rows / 2 && row <= rows && !line.cells.empty() && isSection(line.cells.front().glyph)) section = at;
        at = end + 1;
    }
    return text.size();
}

std::string Screen::squeeze(const std::string& text, int rows) {
    long extra = 1 - rows;
    for (char c : text) extra += c == '\n';
    if (extra <= 0) return text;
    std::vector<std::string> lines;
    long blank = 0;
    for (size_t at = 0; at <= text.size();) {
        size_t end = std::min(text.find('\n', at), text.size());
        lines.push_back(text.substr(at, end - at));
        if (lines.back().empty()) ++blank;
        at = end + 1;
    }
    bool sections = extra > blank;
    std::string out;
    for (size_t i = 0; i < lines.size(); ++i) {
        bool last = i + 1 == lines.size();
        if (!last && lines[i].empty() && extra > 0) {
            --extra;
            continue;
        }
        if (sections && lines[i].find("\xe2\x95\xa0") != std::string::npos) continue;  // ╠
        out += lines[i];
        if (!last) out += '\n';
    }
    return out;
}

void Screen::keepWhole() {
    if (filter) filter->whole = true;
}

void Screen::install() {
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    haveMode = GetConsoleMode(console, &oldMode) != 0;
    if (haveMode) SetConsoleMode(console, oldMode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    oldCodePage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    // whole characters only: the console draws a UTF-8 letter cut in two as junk
    setvbuf(stdout, nullptr, _IOFBF, 1 << 16);
#endif
    original = std::cout.rdbuf();
    static Filter instance(original);
    filter = &instance;
    std::cout.rdbuf(filter);
}

void Screen::restore() {
    if (!filter) return;
    std::cout.flush();
    std::cout.rdbuf(original);
    filter = nullptr;
#ifdef _WIN32
    if (oldCodePage) SetConsoleOutputCP(oldCodePage);
    if (haveMode) SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), oldMode);
#endif
}
