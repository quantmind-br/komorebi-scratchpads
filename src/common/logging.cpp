#include "logging.h"
#include <fstream>
#include <mutex>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <iostream>

namespace kspad {
namespace log {

static std::ofstream g_log_file;
static Level g_min_level = Level::Info;
static std::mutex g_mutex;

static std::string timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    std::tm tm_buf;
    localtime_s(&tm_buf, &time);
    std::ostringstream ss;
    ss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S")
       << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

static const char* level_str(Level level) {
    switch (level) {
        case Level::Debug: return "DEBUG";
        case Level::Info:  return "INFO ";
        case Level::Warn:  return "WARN ";
        case Level::Error: return "ERROR";
    }
    return "?????";
}

static void write_log(Level level, const std::string& msg) {
    if (level < g_min_level) return;
    std::lock_guard<std::mutex> lock(g_mutex);
    std::string line = "[" + timestamp() + "] [" + level_str(level) + "] " + msg + "\n";
    if (g_log_file.is_open()) {
        g_log_file << line;
        g_log_file.flush();
    }
    // Also write to stderr for debugging
    std::cerr << line;
}

void init(const std::string& log_file_path, Level min_level) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_min_level = min_level;
    if (!log_file_path.empty()) {
        g_log_file.open(log_file_path, std::ios::app);
    }
}

void set_level(Level level) {
    g_min_level = level;
}

void debug(const std::string& msg) { write_log(Level::Debug, msg); }
void info(const std::string& msg)  { write_log(Level::Info, msg); }
void warn(const std::string& msg)  { write_log(Level::Warn, msg); }
void error(const std::string& msg) { write_log(Level::Error, msg); }

} // namespace log
} // namespace kspad
