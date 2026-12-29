#include "session.h"
#include "reactor_state.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

int level() {
    static const int value = [] {
        const char* v = std::getenv("LOG_LEVEL");
        std::string name = v ? v : "";
        return name == "info" ? 1 : name == "debug" || name == "trace" ? 2 : 0;
    }();
    return value;
}

double seconds() {
    static const auto start = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

} // namespace

void Session::event(int turn, const std::string& type, const std::string& message) {
    if (level() < 1) return;
    std::fprintf(stderr, "%.2f %s turn=%d %s\n", seconds(), type.c_str(), turn, message.c_str());
    std::fflush(stderr);  // some Windows builds hold it back when it goes to a file
}

void Session::input(const std::string& raw) {
    if (level() < 2) return;
    std::string clean;
    for (unsigned char c : raw) clean += c < 0x20 || c == 0x7f ? '?' : static_cast<char>(c);
    std::fprintf(stderr, "%.2f input \"%s\"\n", seconds(), clean.c_str());
    std::fflush(stderr);
}

void Session::state(const char* what, const ReactorState& s) {
    if (level() < (std::string(what) == "turn" ? 2 : 1)) return;
    std::fprintf(stderr,
        "%.2f %s turn=%d level=%s score=%d high=%d temp=%.1f neutrons=%.0f rods=%.3f target=%.3f coolant=%.1f"
        " fuel=%.2f xenon=%.1f pressure=%.1f mw=%.1f demand=%.1f diesel=%.1f/%d turbine=%d eccs=%d"
        " integrity=%.1f running=%d paused=%d scrams=%d achievements=%d over=\"%s\"\n",
        seconds(), what, s.turns, s.currentDifficulty.name.c_str(), s.score, s.highScore, s.temperature, s.neutrons,
        s.controlRods, s.rodTarget, s.coolant, s.fuel, s.xenonLevel, s.steamPressure, s.electricityOutput,
        s.gridDemand, s.dieselFuel, s.dieselRunning ? 1 : 0, s.turbineOnline ? 1 : 0, s.eccsAvailable ? 1 : 0,
        s.containmentIntegrity, s.running ? 1 : 0, s.paused ? 1 : 0, s.scramCount,
        static_cast<int>(s.unlockedAchievements.size()), s.gameOverReason.c_str());
    std::fflush(stderr);
}
