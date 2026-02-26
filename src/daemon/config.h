#pragma once

#include <string>
#include <map>
#include "common/types.h"

namespace kspad {

struct AppConfig {
    int animation_duration_ms = 150;
    AnimationStyle animation_style = AnimationStyle::None;
    std::string log_level = "info";
    std::map<std::string, ScratchpadConfig> scratchpads;
};

// Load configuration from JSON file
bool LoadConfig(const std::string& path, AppConfig& out);

// Get default config path (~/.config/kspad/config.json)
std::string GetDefaultConfigPath();

} // namespace kspad
