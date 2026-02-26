#include "config.h"
#include "common/logging.h"
#include "common/json.hpp"
#include <fstream>
#include <sstream>

namespace kspad {

static AnimationStyle ParseAnimationStyle(const std::string& s) {
    if (s == "slide_down")  return AnimationStyle::SlideDown;
    if (s == "slide_up")    return AnimationStyle::SlideUp;
    if (s == "slide_left")  return AnimationStyle::SlideLeft;
    if (s == "slide_right") return AnimationStyle::SlideRight;
    if (s == "fade")        return AnimationStyle::Fade;
    return AnimationStyle::None;
}

static MatchKind ParseMatchKind(const std::string& s) {
    if (s == "class") return MatchKind::Class;
    if (s == "title") return MatchKind::Title;
    if (s == "exe")   return MatchKind::Exe;
    return MatchKind::Class;
}

static MatchStrategy ParseMatchStrategy(const std::string& s) {
    if (s == "equals")     return MatchStrategy::Equals;
    if (s == "contains")   return MatchStrategy::Contains;
    if (s == "startswith") return MatchStrategy::StartsWith;
    return MatchStrategy::Equals;
}

std::string GetDefaultConfigPath() {
    const char* userprofile = getenv("USERPROFILE");
    if (!userprofile) return {};
    return std::string(userprofile) + "\\.config\\kspad\\config.json";
}

bool LoadConfig(const std::string& path, AppConfig& out) {
    std::ifstream file(path);
    if (!file.is_open()) {
        log::error("Cannot open config file: " + path);
        return false;
    }

    std::stringstream ss;
    ss << file.rdbuf();

    try {
        auto j = nlohmann::json::parse(ss.str());

        // Parse general settings
        if (j.contains("general")) {
            auto& gen = j["general"];
            if (gen.contains("animation_duration_ms"))
                out.animation_duration_ms = gen["animation_duration_ms"].get<int>();
            if (gen.contains("animation_style"))
                out.animation_style = ParseAnimationStyle(gen["animation_style"].get<std::string>());
            if (gen.contains("log_level"))
                out.log_level = gen["log_level"].get<std::string>();
        }

        // Parse scratchpads
        if (j.contains("scratchpads")) {
            for (auto& [name, sp] : j["scratchpads"].items()) {
                ScratchpadConfig cfg;
                cfg.name = name;

                cfg.command = sp.at("command").get<std::string>();

                if (sp.contains("args")) {
                    for (auto& arg : sp["args"]) {
                        cfg.args.push_back(arg.get<std::string>());
                    }
                }

                // Match
                auto& match = sp.at("match");
                cfg.match.kind = ParseMatchKind(match.at("kind").get<std::string>());
                cfg.match.value = match.at("value").get<std::string>();
                if (match.contains("strategy"))
                    cfg.match.strategy = ParseMatchStrategy(match["strategy"].get<std::string>());

                // Position
                if (sp.contains("position")) {
                    auto& pos = sp["position"];
                    if (pos.contains("x"))       cfg.position.x = pos["x"].get<std::string>();
                    if (pos.contains("y"))       cfg.position.y = pos["y"].get<std::string>();
                    if (pos.contains("width"))   cfg.position.width = pos["width"].get<std::string>();
                    if (pos.contains("height"))  cfg.position.height = pos["height"].get<std::string>();
                    if (pos.contains("monitor")) cfg.position.monitor = pos["monitor"].get<std::string>();
                }

                // Animation (per-scratchpad overrides global)
                cfg.animation.duration_ms = out.animation_duration_ms;
                cfg.animation.style = out.animation_style;
                if (sp.contains("animation")) {
                    auto& anim = sp["animation"];
                    if (anim.contains("style"))
                        cfg.animation.style = ParseAnimationStyle(anim["style"].get<std::string>());
                    if (anim.contains("duration_ms"))
                        cfg.animation.duration_ms = anim["duration_ms"].get<int>();
                }

                // Always on top
                if (sp.contains("always_on_top"))
                    cfg.always_on_top = sp["always_on_top"].get<bool>();

                out.scratchpads[name] = std::move(cfg);
            }
        }

        return true;
    } catch (const std::exception& e) {
        log::error("Failed to parse config: " + std::string(e.what()));
        return false;
    }
}

} // namespace kspad
