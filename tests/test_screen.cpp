#include "doctest.h"
#include "test_helpers.h"

#include "input.h"
#include "renderer.h"
#include "screen.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace testutil;

static std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) out.push_back(line);
    return out;
}

TEST_CASE("width counts cells, not bytes or color codes") {
    CHECK(Screen::width("abc") == 3);
    CHECK(Screen::width("\033[31mabc\033[0m") == 3);
    CHECK(Screen::width("5\xc2\xb0""C") == 3);
    CHECK(Screen::width("\xf0\x9f\x8f\x86") == 2);
    CHECK(Screen::width("\xe2\x98\x80\xef\xb8\x8f") == 2);
}

TEST_CASE("long lines break between words and keep every word") {
    std::string text = "Rods are fully inserted; withdraw slowly and bring the turbine back.\n";
    std::string out = Screen::layout(text, 30);
    for (const auto& line : lines(out)) CHECK(Screen::width(line) <= 30);
    for (char& c : out) if (c == '\n') c = ' ';
    out.back() = '\n';
    CHECK(out == text);
    CHECK(Screen::layout("a prompt: ", 30) == "a prompt: ");
}

TEST_CASE("every box on every screen has a straight right edge") {
    for (Difficulty d : {Difficulty::EASY, Difficulty::NORMAL, Difficulty::HARD, Difficulty::NIGHTMARE}) {
        ReactorState s = makeState(d);
        s.addLogEntry("CRITICAL", "Steam pipe rupture - pressure exceeded 160 bar");
        s.paused = d == Difficulty::HARD;
        s.containmentIntegrity = 50.0;
        s.score = 1234567;
        for (int i = 0; i < static_cast<int>(Achievement::ACHIEVEMENT_COUNT); i += 2) {
            s.unlockedAchievements.insert(static_cast<Achievement>(i));
            s.sessionAchievements.insert(static_cast<Achievement>(i));
        }
        std::ostringstream shown;
        std::istringstream enter("\n\n\n\n");
        std::streambuf* oldOut = std::cout.rdbuf(shown.rdbuf());
        std::streambuf* oldIn = std::cin.rdbuf(enter.rdbuf());
        for (Weather w : {Weather::CLEAR, Weather::HEATWAVE, Weather::COLD_SNAP}) {
            s.currentWeather = w;
            Renderer::displayDashboard(s);
            Renderer::displayScore(s);
        }
        Renderer::displayHelp(s);
        Renderer::displayAchievements(s);
        Renderer::displayLog(s);
        Renderer::displayStatistics(s);
        Renderer::displayFinalScore(s);
        std::cout.rdbuf(oldOut);
        std::cin.rdbuf(oldIn);

        int box = 0;
        for (const auto& line : lines(Screen::layout(shown.str(), 80))) {
            CAPTURE(line);
            if (line.find("\xe2\x95\x94") != std::string::npos || line.find("\xe2\x95\xad") != std::string::npos) {
                box = Screen::width(line);
            }
            bool inBox = line.find("\xe2\x95\x91") != std::string::npos || line.find("\xe2\x94\x82") != std::string::npos
                      || line.find("\xe2\x95\xa0") != std::string::npos;
            if (inBox) CHECK(Screen::width(line) == box);
        }
    }
}

TEST_CASE("a tall page is cut at a section, a short one is not") {
    std::string text = "\xe2\x95\x94\n1\n2\n3\n4\n\xe2\x95\xa0\n6\n7\n8\n";
    CHECK(Screen::pageBreak(text, 20) == text.size());
    CHECK(text.substr(0, Screen::pageBreak(text, 6)) == "\xe2\x95\x94\n1\n2\n3\n4\n");
    CHECK(lines(text.substr(0, Screen::pageBreak(text, 3))).size() == 3);
}

TEST_CASE("control codes in a mistyped command are not echoed") {
    ReactorState s = makeState();
    CHECK(InputHandler::applyCommand(s, "\033[A") == InputResult::CONTINUE);
    REQUIRE(s.messages.size() == 1);
    CHECK(s.messages[0].text.find("'[a'") != std::string::npos);
}

TEST_CASE("blank lines give way when a turn is too long for the window") {
    std::string text = "\na\n\nb\n\nprompt: ";
    CHECK(Screen::squeeze(text, 6) == text);
    CHECK(Screen::squeeze(text, 5) == "a\n\nb\n\nprompt: ");
    CHECK(Screen::squeeze(text, 3) == "a\nb\nprompt: ");
    std::string box = "news\n\n\xe2\x95\x94\n1\n\xe2\x95\xa0\n2\n\xe2\x95\x9a\n\nprompt: ";
    CHECK(Screen::squeeze(box, 7) == "news\n\xe2\x95\x94\n1\n\xe2\x95\xa0\n2\n\xe2\x95\x9a\nprompt: ");
    CHECK(Screen::squeeze(box, 6) == "news\n\xe2\x95\x94\n1\n2\n\xe2\x95\x9a\nprompt: ");
}
