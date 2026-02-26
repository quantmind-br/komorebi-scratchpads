#pragma once

#include <windows.h>
#include <string>
#include "common/types.h"

namespace kspad {

class Scratchpad {
public:
    explicit Scratchpad(const ScratchpadConfig& config);

    // Core operations
    void toggle();
    void show();
    void hide();
    std::string status() const;

    // Window management
    bool findWindow();
    void launchApplication();
    void positionWindow();

    // State queries
    const ScratchpadConfig& config() const { return m_config; }
    ScratchpadState state() const { return m_state; }
    HWND hwnd() const { return m_hwnd; }
    bool isValid() const;

    // Called by daemon when polling for launched windows
    bool checkLaunching();

    // Called when window is destroyed externally
    void onWindowDestroyed();

    // Update config (for reload)
    void updateConfig(const ScratchpadConfig& config);

private:
    ScratchpadConfig m_config;
    ScratchpadState m_state = ScratchpadState::Uninitialized;
    HWND m_hwnd = nullptr;
    DWORD m_pid = 0;
    DWORD m_launch_time = 0;

    Rect resolvePosition() const;
    HMONITOR getTargetMonitor() const;
};

} // namespace kspad
