# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

**kspad** — a scratchpad manager for Windows that integrates with the Komorebi tiling window manager. Toggle any window as a floating overlay with hotkeys. Daemon + CLI architecture over Windows Named Pipes.

## Build & Run

```powershell
# Build (MinGW + CMake)
cmake -B build -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM=make
cmake --build build

# Install (builds + copies to ~/.local/bin + PATH setup)
.\install.ps1

# Run daemon
Start-Process kspad -WindowStyle Hidden

# CLI
kspadc toggle <name>
kspadc reload
kspadc status-all
kspadc quit
```

## Tests

Catch2 v3 (fetched via CMake FetchContent). Test files in `tests/`.

```powershell
# Build and run all tests
cmake --build build --target kspad_tests && ctest --test-dir build -V

# Run a single test by name
./build/kspad_tests.exe "LoadConfig - valid config"

# Run tests matching a tag
./build/kspad_tests.exe "[config]"
```

Tests write temp files to `%TEMP%` and clean up after themselves. Coverage flags (`-fprofile-arcs -ftest-coverage`) are enabled on the test target.

Current coverage: config parsing (JSON validation, defaults, animation styles, match strategies).

## Architecture

C++17, single-threaded daemon (`kspad.exe`) with event loop via `WaitForMultipleObjects`. CLI client (`kspadc.exe`) sends JSON commands over Named Pipe `\\.\pipe\kspad`.

### Three libraries, two binaries

- **`kspad_common`** (static lib) — Types, logging, WinAPI helpers, vendored `json.hpp` (nlohmann). Linked by both binaries.
- **`kspad`** (Win32 GUI app, no console) — Daemon: event loop, scratchpad state machines, window matching, animations, Komorebi event subscription.
- **`kspadc`** (console app) — CLI: argument parsing, Named Pipe client. Fire-and-forget from whkd.

### Event loop (`daemon.cpp`)

`WaitForMultipleObjects` on two event handles + 100ms timeout:
1. **IPC event** — client connected to named pipe, read JSON command, dispatch, respond
2. **Komorebi event** — `komorebic subscribe-pipe` sends window events (destruction, focus changes)
3. **Timeout** — polls `checkLaunching()` on each scratchpad waiting for a newly-launched process to create its window

### Scratchpad state machine (`scratchpad.cpp`)

```
Uninitialized ──findWindow()──→ Hidden
      │                            │
      └──launchApplication()──→ Launching ──checkLaunching()──→ show() → Visible
                                                                           │
                                      Hidden ←──hide()── Visible ←──focus()──┘
```

**Toggle logic**: `Visible + Focused → hide`, `Visible + Unfocused → focus`, `Hidden → show`, `Uninitialized → launch`.

### Window hiding: DWM cloaking

Windows are hidden via `DwmSetWindowAttribute(DWMWA_CLOAK)`, not `SW_HIDE`. Cloaking removes the window from taskbar and Alt+Tab while preserving its HWND state. Uncloaking must happen _before_ `SetWindowPos` on show.

### IPC protocol

CLI sends JSON: `{"command":"toggle","name":"terminal"}`. Daemon responds: `{"success":true,"message":"..."}`. One command per pipe connection (connect → write → read → disconnect cycle). Overlapped I/O on the daemon side.

### Key modules

| File | Role |
|------|------|
| `daemon/daemon.cpp` | Event loop, command dispatch, config reload |
| `daemon/scratchpad.cpp` | Per-scratchpad state machine (toggle/show/hide/launch) |
| `daemon/window_matcher.cpp` | `EnumWindows` callback matching by class/title/exe |
| `daemon/animation.cpp` | Slide + fade with EaseOutQuad at 60 FPS |
| `daemon/ipc_server.cpp` | Named Pipe server with overlapped I/O |
| `daemon/komorebi.cpp` | `komorebic subscribe-pipe` integration |
| `common/types.h` | All data structures: `Command`, `ScratchpadConfig`, `MatchSpec`, `PositionSpec`, enums |
| `common/winapi_helpers.cpp` | `SetForegroundWindowEx`, `CloakWindow`, DPI/monitor helpers, UTF-8↔wide |

### Conventions

- All code in `kspad` namespace
- UTF-8 internally, converted to wide strings at WinAPI boundaries via `Utf8ToWide`/`WideToUtf8`
- Bool return codes + `log::info`/`warn`/`error` for error handling (no exceptions)
- Compiler defines: `UNICODE`, `_UNICODE`, `WIN32_LEAN_AND_MEAN`, `NOMINMAX`
- Links `dwmapi` for DWM cloaking

## Config

Runtime config: `~\.config\kspad\config.json` — defines scratchpads with match rules, position (pixels/percent/center), animation, and always-on-top.

Logs: `%LOCALAPPDATA%\kspad\kspad.log` — set `"log_level": "debug"` for verbose output.
