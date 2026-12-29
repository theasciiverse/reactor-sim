#pragma once

#include <string>

// Everything the game prints passes through here on its way to the terminal:
// boxes get a straight right edge, long lines break between words, and a page
// taller than the window waits for Enter. Not used by the unit tests' game code.
class Screen {
public:
    // Puts the filter behind std::cout; on Windows also UTF-8 and colors
    static void install();
    static void restore();

    // The text up to the next prompt is a turn: where it doesn't fit, it is squeezed,
    // and only then the news and the dashboard get a page each
    static void keepWhole();

    // Pure layout of whole lines for a window that many columns wide
    static std::string layout(const std::string& text, int columns);
    // Cells a text takes on the screen, color codes not counted
    static int width(const std::string& text);
    // How many of the lines go on a page of `rows`: up to a section of a box if possible
    static size_t pageBreak(const std::string& text, int rows);
    // Leaves out blank lines, from the top, then the lines between the sections of a
    // box, when the text is taller than `rows`
    static std::string squeeze(const std::string& text, int rows);
};
