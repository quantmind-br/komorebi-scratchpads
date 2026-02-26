#include "daemon.h"
#include "common/logging.h"
#include "common/winapi_helpers.h"
#include "common/json.hpp"

namespace kspad {

Daemon::Daemon() = default;
Daemon::~Daemon() = default;

bool Daemon::initialize(const std::string& config_path) {
    m_config_path = config_path.empty() ? GetDefaultConfigPath() : config_path;

    // Initialize logging
    const char* localappdata = getenv("LOCALAPPDATA");
    std::string log_dir = localappdata ? std::string(localappdata) + "\\kspad" : ".";
    CreateDirectoryW(Utf8ToWide(log_dir).c_str(), nullptr);
    log::init(log_dir + "\\kspad.log");

    log::info("=== kspad daemon starting ===");
    log::info("Config path: " + m_config_path);

    // Load configuration
    if (!loadConfig()) {
        log::error("Failed to load configuration");
        return false;
    }

    // Initialize IPC server
    if (!m_ipc_server.create()) {
        log::error("Failed to create IPC server");
        return false;
    }

    // Initialize Komorebi integration (non-fatal if it fails)
    m_komorebi.initialize();

    log::info("Daemon initialized with " + std::to_string(m_scratchpads.size()) + " scratchpad(s)");
    return true;
}

bool Daemon::loadConfig() {
    AppConfig new_config;
    if (!LoadConfig(m_config_path, new_config)) {
        return false;
    }

    m_app_config = new_config;

    // Update or create scratchpads
    // Remove scratchpads that no longer exist in config
    for (auto it = m_scratchpads.begin(); it != m_scratchpads.end(); ) {
        if (new_config.scratchpads.find(it->first) == new_config.scratchpads.end()) {
            log::info("Removing scratchpad: " + it->first);
            it->second.hide();
            it = m_scratchpads.erase(it);
        } else {
            ++it;
        }
    }

    // Add or update scratchpads
    for (auto& [name, cfg] : new_config.scratchpads) {
        auto it = m_scratchpads.find(name);
        if (it != m_scratchpads.end()) {
            it->second.updateConfig(cfg);
            log::info("Updated scratchpad: " + name);
        } else {
            m_scratchpads.emplace(name, Scratchpad(cfg));
            log::info("Added scratchpad: " + name);
        }
    }

    // Set log level
    if (m_app_config.log_level == "debug") log::set_level(log::Level::Debug);
    else if (m_app_config.log_level == "warn") log::set_level(log::Level::Warn);
    else if (m_app_config.log_level == "error") log::set_level(log::Level::Error);
    else log::set_level(log::Level::Info);

    return true;
}

void Daemon::run() {
    m_running = true;
    log::info("Daemon event loop started");

    while (m_running) {
        // Build event handles array
        HANDLE events[2];
        DWORD event_count = 0;

        events[event_count++] = m_ipc_server.getEvent();

        bool has_komorebi = m_komorebi.isActive() && m_komorebi.getEvent();
        if (has_komorebi) {
            events[event_count++] = m_komorebi.getEvent();
        }

        DWORD result = WaitForMultipleObjects(event_count, events, FALSE, 100);

        switch (result) {
            case WAIT_OBJECT_0: {
                // IPC message
                Command cmd;
                if (m_ipc_server.poll(cmd)) {
                    Response resp = handleCommand(cmd);
                    m_ipc_server.respond(resp);
                }
                break;
            }
            case WAIT_OBJECT_0 + 1: {
                // Komorebi event
                if (has_komorebi) {
                    std::string event_json;
                    if (m_komorebi.pollEvent(event_json)) {
                        processKomorebiEvent(event_json);
                    }
                }
                break;
            }
            case WAIT_TIMEOUT:
                // Check for launching windows
                pollLaunchingWindows();
                break;
            case WAIT_FAILED:
                log::error("WaitForMultipleObjects failed: " + std::to_string(GetLastError()));
                break;
        }
    }

    log::info("Daemon event loop ended");
}

void Daemon::stop() {
    m_running = false;
}

Response Daemon::handleCommand(const Command& cmd) {
    switch (cmd.type) {
        case CommandType::Toggle:    return handleToggle(cmd.scratchpad_name);
        case CommandType::Show:      return handleShow(cmd.scratchpad_name);
        case CommandType::Hide:      return handleHide(cmd.scratchpad_name);
        case CommandType::HideAll:   return handleHideAll();
        case CommandType::Status:    return handleStatus(cmd.scratchpad_name);
        case CommandType::StatusAll: return handleStatusAll();
        case CommandType::Reload:    return handleReload();
        case CommandType::Quit:
            stop();
            return {true, "Daemon shutting down"};
    }
    return {false, "Unknown command"};
}

Response Daemon::handleToggle(const std::string& name) {
    auto it = m_scratchpads.find(name);
    if (it == m_scratchpads.end()) {
        return {false, "Unknown scratchpad: " + name};
    }
    it->second.toggle();
    return {true, "Toggled " + name};
}

Response Daemon::handleShow(const std::string& name) {
    auto it = m_scratchpads.find(name);
    if (it == m_scratchpads.end()) {
        return {false, "Unknown scratchpad: " + name};
    }
    it->second.show();
    return {true, "Shown " + name};
}

Response Daemon::handleHide(const std::string& name) {
    auto it = m_scratchpads.find(name);
    if (it == m_scratchpads.end()) {
        return {false, "Unknown scratchpad: " + name};
    }
    it->second.hide();
    return {true, "Hidden " + name};
}

Response Daemon::handleHideAll() {
    int count = 0;
    for (auto& [name, sp] : m_scratchpads) {
        if (sp.state() == ScratchpadState::Visible) {
            sp.hide();
            count++;
        }
    }
    return {true, "Hidden " + std::to_string(count) + " scratchpad(s)"};
}

Response Daemon::handleStatus(const std::string& name) {
    auto it = m_scratchpads.find(name);
    if (it == m_scratchpads.end()) {
        return {false, "Unknown scratchpad: " + name};
    }
    return {true, it->second.status()};
}

Response Daemon::handleStatusAll() {
    std::string result = "[";
    bool first = true;
    for (auto& [name, sp] : m_scratchpads) {
        if (!first) result += ",";
        result += sp.status();
        first = false;
    }
    result += "]";
    return {true, result};
}

Response Daemon::handleReload() {
    if (loadConfig()) {
        return {true, "Configuration reloaded"};
    }
    return {false, "Failed to reload configuration"};
}

void Daemon::processKomorebiEvent(const std::string& event_json) {
    try {
        auto j = nlohmann::json::parse(event_json);
        // Komorebi sends events with an "event" field containing the event type
        if (!j.contains("event")) return;
        auto& event = j["event"];

        std::string event_type;
        if (event.is_object()) {
            // Events like {"event": {"type": "FocusChange", ...}}
            if (event.contains("type")) {
                event_type = event["type"].get<std::string>();
            }
        } else if (event.is_string()) {
            event_type = event.get<std::string>();
        }

        if (event_type.empty()) return;

        log::debug("Komorebi event: " + event_type);

        // We mainly care about window destruction to invalidate handles
        // and manage events to re-float our scratchpads
    } catch (const std::exception& e) {
        log::debug("Failed to parse Komorebi event: " + std::string(e.what()));
    }
}

void Daemon::pollLaunchingWindows() {
    for (auto& [name, sp] : m_scratchpads) {
        sp.checkLaunching();
    }
}

} // namespace kspad
