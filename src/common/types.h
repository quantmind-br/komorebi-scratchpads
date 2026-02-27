#pragma once

#include <string>
#include <vector>
#include <windows.h>

namespace kspad {

// Command sent from CLI to daemon over named pipe
enum class CommandType {
    Toggle,
    Show,
    Hide,
    HideAll,
    Status,
    StatusAll,
    Reload,
    Quit
};

struct Command {
    CommandType type;
    std::string scratchpad_name;
};

struct Response {
    bool success;
    std::string message;
};

// Window matching
enum class MatchKind { Class, Title, Exe };
enum class MatchStrategy { Equals, Contains, StartsWith };

struct MatchSpec {
    MatchKind kind;
    std::string value;
    MatchStrategy strategy;
};

// Position specification
struct PositionSpec {
    std::string x;       // "5%", "100", "center"
    std::string y;
    std::string width;   // "90%", "1920"
    std::string height;
    std::string monitor; // "active", "primary", "0", "1"
};

// Animation
enum class AnimationStyle {
    SlideDown,
    SlideUp,
    SlideLeft,
    SlideRight,
    Fade,
    None
};

struct AnimationSpec {
    AnimationStyle style = AnimationStyle::None;
    int duration_ms = 150;
};

// Resolved absolute pixel rectangle
struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// Scratchpad configuration (parsed from JSON)
struct ScratchpadConfig {
    std::string name;
    std::string command;
    std::vector<std::string> args;
    MatchSpec match;
    PositionSpec position;
    AnimationSpec animation;
    bool always_on_top = false;
};

// Scratchpad runtime state
enum class ScratchpadState {
    Uninitialized,
    Hidden,
    Visible,
    Launching
};

constexpr const char* PIPE_NAME = "\\\\.\\pipe\\kspad";

} // namespace kspad
