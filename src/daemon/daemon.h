#pragma once

#include <map>
#include <string>
#include "common/types.h"
#include "config.h"
#include "scratchpad.h"
#include "ipc_server.h"
#include "komorebi.h"

namespace kspad {

class Daemon {
public:
    Daemon();
    ~Daemon();

    bool initialize(const std::string& config_path);
    void run();
    void stop();

private:
    std::string m_config_path;
    AppConfig m_app_config;
    std::map<std::string, Scratchpad> m_scratchpads;

    IpcServer m_ipc_server;
    KomorebiIntegration m_komorebi;

    bool m_running = false;

    // Command handling
    Response handleCommand(const Command& cmd);
    Response handleToggle(const std::string& name);
    Response handleShow(const std::string& name);
    Response handleHide(const std::string& name);
    Response handleHideAll();
    Response handleStatus(const std::string& name);
    Response handleStatusAll();
    Response handleReload();

    // Event processing
    void processKomorebiEvent(const std::string& event_json);
    void pollLaunchingWindows();

    // Config
    bool loadConfig();
};

} // namespace kspad
