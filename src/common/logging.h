#pragma once

#include <string>

namespace kspad {
namespace log {

enum class Level { Debug, Info, Warn, Error };

void init(const std::string& log_file_path, Level min_level = Level::Info);
void set_level(Level level);

void debug(const std::string& msg);
void info(const std::string& msg);
void warn(const std::string& msg);
void error(const std::string& msg);

} // namespace log
} // namespace kspad
