#pragma once

#include <string>

struct ReactorState;

// Session log on stderr: LOG_LEVEL=info has the plant's events and results,
// debug adds every line typed and the state after it. Off by default.
namespace Session {
    void event(int turn, const std::string& type, const std::string& message);
    void input(const std::string& raw);
    void state(const char* what, const ReactorState& s);
}
