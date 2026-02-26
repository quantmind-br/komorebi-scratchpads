#pragma once

#include <windows.h>
#include <string>
#include "types.h"

namespace kspad {

// Force a window to foreground, working around Windows restrictions
void SetForegroundWindowEx(HWND hwnd);

// Convert wide string to UTF-8
std::string WideToUtf8(const std::wstring& wide);

// Convert UTF-8 to wide string
std::wstring Utf8ToWide(const std::string& utf8);

// Get the target monitor based on spec ("active", "primary", "0", etc.)
HMONITOR GetTargetMonitor(const std::string& monitor_spec);

// Resolve a position spec to absolute pixel Rect on the given monitor
Rect ResolvePosition(const PositionSpec& spec, HMONITOR hmon);

// Cloak/uncloak a window using DWM (hides from taskbar and alt-tab)
void CloakWindow(HWND hwnd, bool cloak);

// Get executable name from a window handle
std::string GetWindowExeName(HWND hwnd);

} // namespace kspad
