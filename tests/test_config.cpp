#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "daemon/config.h"
#include <fstream>
#include <filesystem>

using namespace kspad;

TEST_CASE("LoadConfig - valid config", "[config]") {
    // Create temp config file
    const char* tempDir = std::getenv("TEMP");
    REQUIRE(tempDir != nullptr);
    std::string path = std::string(tempDir) + "\\kspad_test_config.json";

    std::string json = R"({
        "general": {
            "animation_duration_ms": 200,
            "animation_style": "fade",
            "log_level": "debug"
        },
        "scratchpads": {
            "testepad": {
                "command": "notepad.exe",
                "args": ["test.txt"],
                "match": {
                    "kind": "title",
                    "value": "Notepad",
                    "strategy": "equals"
                },
                "position": {
                    "x": "10%",
                    "y": "20%",
                    "width": "80%",
                    "height": "60%",
                    "monitor": "primary"
                },
                "animation": {
                    "style": "slide_down",
                    "duration_ms": 100
                },
                "always_on_top": false
            }
        }
    })";

    std::ofstream(path) << json;

    AppConfig cfg;
    bool result = LoadConfig(path, cfg);

    REQUIRE(result == true);
    REQUIRE(cfg.animation_duration_ms == 200);
    REQUIRE(cfg.animation_style == AnimationStyle::Fade);
    REQUIRE(cfg.log_level == "debug");
    REQUIRE(cfg.scratchpads.size() == 1);

    auto& sp = cfg.scratchpads["testepad"];
    REQUIRE(sp.name == "testepad");
    REQUIRE(sp.command == "notepad.exe");
    REQUIRE(sp.args.size() == 1);
    REQUIRE(sp.args[0] == "test.txt");
    REQUIRE(sp.match.kind == MatchKind::Title);
    REQUIRE(sp.match.value == "Notepad");
    REQUIRE(sp.match.strategy == MatchStrategy::Equals);
    REQUIRE(sp.position.x == "10%");
    REQUIRE(sp.position.y == "20%");
    REQUIRE(sp.position.width == "80%");
    REQUIRE(sp.position.height == "60%");
    REQUIRE(sp.position.monitor == "primary");
    REQUIRE(sp.animation.style == AnimationStyle::SlideDown);
    REQUIRE(sp.animation.duration_ms == 100);
    REQUIRE(sp.always_on_top == false);

    std::filesystem::remove(path);
}

TEST_CASE("LoadConfig - missing file", "[config]") {
    AppConfig cfg;
    bool result = LoadConfig("C:\\nonexistent\\path\\config.json", cfg);
    REQUIRE(result == false);
}

TEST_CASE("LoadConfig - invalid json", "[config]") {
    const char* tempDir = std::getenv("TEMP");
    REQUIRE(tempDir != nullptr);
    std::string path = std::string(tempDir) + "\\kspad_test_invalid.json";

    std::ofstream(path) << "this is not valid json {{{";

    AppConfig cfg;
    bool result = LoadConfig(path, cfg);

    REQUIRE(result == false);

    std::filesystem::remove(path);
}

TEST_CASE("LoadConfig - minimal config", "[config]") {
    const char* tempDir = std::getenv("TEMP");
    REQUIRE(tempDir != nullptr);
    std::string path = std::string(tempDir) + "\\kspad_test_minimal.json";

    std::string json = R"({
        "scratchpads": {
            "minimal": {
                "command": "calc.exe",
                "match": {
                    "kind": "class",
                    "value": "CalcFrame"
                }
            }
        }
    })";

    std::ofstream(path) << json;

    AppConfig cfg;
    cfg.animation_duration_ms = 150;  // default
    cfg.animation_style = AnimationStyle::None;  // default

    bool result = LoadConfig(path, cfg);

    REQUIRE(result == true);
    REQUIRE(cfg.scratchpads.size() == 1);

    auto& sp = cfg.scratchpads["minimal"];
    REQUIRE(sp.command == "calc.exe");
    REQUIRE(sp.match.kind == MatchKind::Class);
    REQUIRE(sp.match.value == "CalcFrame");
    REQUIRE(sp.match.strategy == MatchStrategy::Equals);  // default
    REQUIRE(sp.animation.duration_ms == 150);  // inherits from global default
    REQUIRE(sp.animation.style == AnimationStyle::None);  // inherits from global default
    REQUIRE(sp.always_on_top == false);  // default

    std::filesystem::remove(path);
}

TEST_CASE("GetDefaultConfigPath", "[config]") {
    std::string path = GetDefaultConfigPath();
    REQUIRE(path.find(".config\\kspad\\config.json") != std::string::npos);
}

TEST_CASE("LoadConfig - all animation styles", "[config]") {
    const char* tempDir = std::getenv("TEMP");
    REQUIRE(tempDir != nullptr);
    std::string path = std::string(tempDir) + "\\kspad_test_anim.json";

    std::string json = R"({
        "scratchpads": {
            "slide_down": {
                "command": "app.exe",
                "match": { "kind": "exe", "value": "app.exe" },
                "animation": { "style": "slide_down" }
            },
            "slide_up": {
                "command": "app.exe",
                "match": { "kind": "exe", "value": "app.exe" },
                "animation": { "style": "slide_up" }
            },
            "slide_left": {
                "command": "app.exe",
                "match": { "kind": "exe", "value": "app.exe" },
                "animation": { "style": "slide_left" }
            },
            "slide_right": {
                "command": "app.exe",
                "match": { "kind": "exe", "value": "app.exe" },
                "animation": { "style": "slide_right" }
            },
            "fade": {
                "command": "app.exe",
                "match": { "kind": "exe", "value": "app.exe" },
                "animation": { "style": "fade" }
            },
            "none": {
                "command": "app.exe",
                "match": { "kind": "exe", "value": "app.exe" },
                "animation": { "style": "none" }
            }
        }
    })";

    std::ofstream(path) << json;

    AppConfig cfg;
    bool result = LoadConfig(path, cfg);

    REQUIRE(result == true);
    REQUIRE(cfg.scratchpads["slide_down"].animation.style == AnimationStyle::SlideDown);
    REQUIRE(cfg.scratchpads["slide_up"].animation.style == AnimationStyle::SlideUp);
    REQUIRE(cfg.scratchpads["slide_left"].animation.style == AnimationStyle::SlideLeft);
    REQUIRE(cfg.scratchpads["slide_right"].animation.style == AnimationStyle::SlideRight);
    REQUIRE(cfg.scratchpads["fade"].animation.style == AnimationStyle::Fade);
    REQUIRE(cfg.scratchpads["none"].animation.style == AnimationStyle::None);

    std::filesystem::remove(path);
}

TEST_CASE("LoadConfig - all match strategies", "[config]") {
    const char* tempDir = std::getenv("TEMP");
    REQUIRE(tempDir != nullptr);
    std::string path = std::string(tempDir) + "\\kspad_test_match.json";

    std::string json = R"({
        "scratchpads": {
            "equals": {
                "command": "app.exe",
                "match": { "kind": "title", "value": "Exact", "strategy": "equals" }
            },
            "contains": {
                "command": "app.exe",
                "match": { "kind": "title", "value": "Partial", "strategy": "contains" }
            },
            "startswith": {
                "command": "app.exe",
                "match": { "kind": "title", "value": "Start", "strategy": "startswith" }
            }
        }
    })";

    std::ofstream(path) << json;

    AppConfig cfg;
    bool result = LoadConfig(path, cfg);

    REQUIRE(result == true);
    REQUIRE(cfg.scratchpads["equals"].match.strategy == MatchStrategy::Equals);
    REQUIRE(cfg.scratchpads["contains"].match.strategy == MatchStrategy::Contains);
    REQUIRE(cfg.scratchpads["startswith"].match.strategy == MatchStrategy::StartsWith);

    std::filesystem::remove(path);
}
