#include "scratchpad.h"
#include "window_matcher.h"
#include "animation.h"
#include "common/winapi_helpers.h"
#include "common/logging.h"
#include <sstream>

namespace kspad {

static constexpr DWORD LAUNCH_TIMEOUT_MS = 10000; // 10 seconds

Scratchpad::Scratchpad(const ScratchpadConfig& config)
    : m_config(config) {}

bool Scratchpad::isValid() const {
    return m_hwnd && IsWindow(m_hwnd);
}

void Scratchpad::toggle() {
    // Validate cached HWND
    if (m_hwnd && !IsWindow(m_hwnd)) {
        log::info("[" + m_config.name + "] Cached HWND is stale, clearing");
        m_hwnd = nullptr;
        m_state = ScratchpadState::Uninitialized;
    }

    // If no window, try to find one
    if (!m_hwnd) {
        if (findWindow()) {
            log::info("[" + m_config.name + "] Found existing window");
            m_state = ScratchpadState::Hidden;
        }
    }

    switch (m_state) {
        case ScratchpadState::Uninitialized:
            log::info("[" + m_config.name + "] No window found, launching application");
            launchApplication();
            break;

        case ScratchpadState::Hidden:
            show();
            break;

        case ScratchpadState::Visible:
            // If visible but not focused, focus it. If focused, hide it.
            if (GetForegroundWindow() != m_hwnd) {
                log::info("[" + m_config.name + "] Focusing existing visible window");
                SetForegroundWindowEx(m_hwnd);
            } else {
                hide();
            }
            break;

        case ScratchpadState::Launching:
            log::info("[" + m_config.name + "] Still launching, waiting...");
            break;
    }
}

void Scratchpad::show() {
    if (!m_hwnd || !IsWindow(m_hwnd)) {
        log::warn("[" + m_config.name + "] Cannot show: invalid HWND");
        return;
    }

    log::info("[" + m_config.name + "] Showing scratchpad");

    Rect pos = resolvePosition();

    // Uncloak first (must happen before positioning)
    CloakWindow(m_hwnd, false);

    // Restore if minimized
    if (IsIconic(m_hwnd)) {
        ShowWindow(m_hwnd, SW_RESTORE);
    }

    // Set topmost
    HWND insertAfter = m_config.always_on_top ? HWND_TOPMOST : HWND_TOP;

    // Apply animation or just position
    if (m_config.animation.style != AnimationStyle::None) {
        SetWindowPos(m_hwnd, insertAfter, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        ApplyShowAnimation(m_hwnd, pos, m_config.animation);
    }

    // Always enforce final position and size (some apps resist resize)
    SetWindowPos(m_hwnd, insertAfter, pos.x, pos.y, pos.width, pos.height,
        SWP_SHOWWINDOW);

    SetForegroundWindowEx(m_hwnd);
    m_state = ScratchpadState::Visible;
}

void Scratchpad::hide() {
    if (!m_hwnd || !IsWindow(m_hwnd)) return;

    log::info("[" + m_config.name + "] Hiding scratchpad");

    // Animate out
    if (m_config.animation.style != AnimationStyle::None) {
        Rect current_pos = resolvePosition();
        ApplyHideAnimation(m_hwnd, current_pos, m_config.animation);
    }

    // Cloak the window (hides from taskbar and alt-tab)
    CloakWindow(m_hwnd, true);

    // Remove topmost
    SetWindowPos(m_hwnd, HWND_NOTOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_HIDEWINDOW);

    m_state = ScratchpadState::Hidden;
}

bool Scratchpad::findWindow() {
    HWND hwnd = FindMatchingWindow(m_config.match);
    if (hwnd) {
        m_hwnd = hwnd;
        GetWindowThreadProcessId(hwnd, &m_pid);
        return true;
    }
    return false;
}

void Scratchpad::launchApplication() {
    std::wstring cmd = Utf8ToWide(m_config.command);
    for (const auto& arg : m_config.args) {
        cmd += L" " + Utf8ToWide(arg);
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    log::info("[" + m_config.name + "] Launching: " + m_config.command);

    BOOL result = CreateProcessW(
        nullptr,
        cmd.data(),
        nullptr, nullptr,
        FALSE,
        0,
        nullptr, nullptr,
        &si, &pi
    );

    if (!result) {
        log::error("[" + m_config.name + "] CreateProcess failed: " + std::to_string(GetLastError()));
        return;
    }

    m_pid = pi.dwProcessId;
    m_launch_time = GetTickCount();
    m_state = ScratchpadState::Launching;

    // Wait briefly for the process to initialize
    WaitForInputIdle(pi.hProcess, 1000);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}

bool Scratchpad::checkLaunching() {
    if (m_state != ScratchpadState::Launching) return false;

    // Check timeout
    if (GetTickCount() - m_launch_time > LAUNCH_TIMEOUT_MS) {
        log::warn("[" + m_config.name + "] Launch timed out");
        m_state = ScratchpadState::Uninitialized;
        m_pid = 0;
        return false;
    }

    // Try to find the window
    if (findWindow()) {
        log::info("[" + m_config.name + "] Window appeared after launch");
        show();
        return true;
    }
    return false;
}

void Scratchpad::onWindowDestroyed() {
    log::info("[" + m_config.name + "] Window destroyed");
    m_hwnd = nullptr;
    m_pid = 0;
    m_state = ScratchpadState::Uninitialized;
}

void Scratchpad::updateConfig(const ScratchpadConfig& config) {
    m_config = config;
}

void Scratchpad::positionWindow() {
    if (!m_hwnd || !IsWindow(m_hwnd)) return;
    Rect pos = resolvePosition();
    SetWindowPos(m_hwnd, nullptr, pos.x, pos.y, pos.width, pos.height,
        SWP_NOZORDER | SWP_NOACTIVATE);
}

Rect Scratchpad::resolvePosition() const {
    HMONITOR hmon = getTargetMonitor();
    return ResolvePosition(m_config.position, hmon);
}

HMONITOR Scratchpad::getTargetMonitor() const {
    return GetTargetMonitor(m_config.position.monitor);
}

std::string Scratchpad::status() const {
    std::ostringstream ss;
    ss << "{";
    ss << "\"name\":\"" << m_config.name << "\",";
    ss << "\"state\":\"";
    switch (m_state) {
        case ScratchpadState::Uninitialized: ss << "uninitialized"; break;
        case ScratchpadState::Hidden:        ss << "hidden"; break;
        case ScratchpadState::Visible:       ss << "visible"; break;
        case ScratchpadState::Launching:     ss << "launching"; break;
    }
    ss << "\",";
    ss << "\"hwnd\":" << reinterpret_cast<uintptr_t>(m_hwnd) << ",";
    ss << "\"pid\":" << m_pid;
    ss << "}";
    return ss.str();
}

} // namespace kspad
