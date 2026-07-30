// logengine/level.hpp
// --------------------
// Defines the severity levels a log message can have, plus helpers to convert
// them to/from text. Keeping this in its own header means every other file
// shares one definition of "what a log level is".
#pragma once

#include <string_view>

namespace logengine {

// Ordered from least to most severe. The underlying int lets us filter:
// "only log messages >= WARN", for example.
enum class Level : int {
    Trace = 0,
    Debug = 1,
    Info  = 2,
    Warn  = 3,
    Error = 4,
    Fatal = 5,
};

// Convert a Level to a fixed-width string for aligned log output.
constexpr std::string_view to_string(Level level) noexcept {
    switch (level) {
        case Level::Trace: return "TRACE";
        case Level::Debug: return "DEBUG";
        case Level::Info:  return "INFO ";
        case Level::Warn:  return "WARN ";
        case Level::Error: return "ERROR";
        case Level::Fatal: return "FATAL";
    }
    return "?????";
}

}  // namespace logengine
