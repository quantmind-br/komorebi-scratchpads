#include "winapi_helpers.h"
#include "logging.h"
#include <dwmapi.h>
#include <psapi.h>
#include <string>
#include <algorithm>

#ifndef DWMWA_CLOAK
#define DWMWA_CLOAK 13
#endif

#ifndef DWMWA_CLOAKED
#define DWMWA_CLOAKED 14
#endif

namespace kspad {

void SetForegroundWindowEx(HWND hwnd) {
    DWORD currentThreadId = GetCurrentThreadId();
    DWORD foregroundThreadId = GetWindowThreadProcessId(GetForegroundWindow(), nullptr);

    bool attached = false;
    if (currentThreadId != foregroundThreadId) {
        attached = AttachThreadInput(currentThreadId, foregroundThreadId, TRUE) != 0;
    }

    SetForegroundWindow(hwnd);
    BringWindowToTop(hwnd);

    if (attached) {
        AttachThreadInput(currentThreadId, foregroundThreadId, FALSE);
    }

    // Fallback: simulate key event to allow SetForegroundWindow
    if (GetForegroundWindow() != hwnd) {
        INPUT input{};
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = 0;
        input.ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &input, sizeof(INPUT));
        SetForegroundWindow(hwnd);
    }
}

std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(),
                                    nullptr, 0, nullptr, nullptr);
    std::string result(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(),
                        result.data(), size, nullptr, nullptr);
    return result;
}

std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(),
                                    nullptr, 0);
    std::wstring result(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(),
                        result.data(), size);
    return result;
}

struct MonitorEnumData {
    int target_index;
    int current_index;
    HMONITOR result;
};

static BOOL CALLBACK MonitorEnumProc(HMONITOR hmon, HDC, LPRECT, LPARAM lParam) {
    auto* data = reinterpret_cast<MonitorEnumData*>(lParam);
    if (data->current_index == data->target_index) {
        data->result = hmon;
        return FALSE;
    }
    data->current_index++;
    return TRUE;
}

HMONITOR GetTargetMonitor(const std::string& monitor_spec) {
    if (monitor_spec == "active" || monitor_spec.empty()) {
        POINT pt;
        GetCursorPos(&pt);
        return MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    }
    if (monitor_spec == "primary") {
        POINT pt{0, 0};
        return MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    }
    // Numeric index
    try {
        int idx = std::stoi(monitor_spec);
        MonitorEnumData data{idx, 0, nullptr};
        EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(&data));
        if (data.result) return data.result;
    } catch (...) {}

    // Fallback to primary
    POINT pt{0, 0};
    return MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
}

static int ResolveValue(const std::string& spec, int total, int size_for_center) {
    if (spec.empty()) return 0;
    if (spec == "center") return (total - size_for_center) / 2;
    if (spec.back() == '%') {
        float pct = std::stof(spec.substr(0, spec.size() - 1)) / 100.0f;
        return static_cast<int>(total * pct);
    }
    return std::stoi(spec);
}

Rect ResolvePosition(const PositionSpec& spec, HMONITOR hmon) {
    MONITORINFO mi{};
    mi.cbSize = sizeof(MONITORINFO);
    GetMonitorInfoW(hmon, &mi);

    RECT workArea = mi.rcWork;
    int monW = workArea.right - workArea.left;
    int monH = workArea.bottom - workArea.top;
    int monX = workArea.left;
    int monY = workArea.top;

    Rect r;
    r.width  = ResolveValue(spec.width, monW, 0);
    r.height = ResolveValue(spec.height, monH, 0);
    r.x = monX + ResolveValue(spec.x, monW, r.width);
    r.y = monY + ResolveValue(spec.y, monH, r.height);
    return r;
}

void CloakWindow(HWND hwnd, bool cloak) {
    if (cloak) {
        ShowWindow(hwnd, SW_HIDE);
    } else {
        ShowWindow(hwnd, SW_SHOW);
    }
}

std::string GetWindowExeName(HWND hwnd) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0) return {};

    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return {};

    wchar_t path[MAX_PATH];
    DWORD size = MAX_PATH;
    std::string result;
    if (QueryFullProcessImageNameW(proc, 0, path, &size)) {
        std::wstring ws(path, size);
        auto pos = ws.find_last_of(L'\\');
        result = WideToUtf8(pos != std::wstring::npos ? ws.substr(pos + 1) : ws);
    }
    CloseHandle(proc);
    return result;
}

} // namespace kspad
