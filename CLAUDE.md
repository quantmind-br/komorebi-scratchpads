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

No test framework exists — test manually by building and running `kspad`/`kspadc`.

## Architecture

C++17, single-threaded daemon (`kspad.exe`) with event loop via `WaitForMultipleObjects`. CLI client (`kspadc.exe`) sends JSON commands over Named Pipe `\\.\pipe\kspad`.

### Source layout

- **`src/common/`** — Static library linked by both targets: types, logging, WinAPI helpers, vendored `json.hpp` (nlohmann)
- **`src/daemon/`** — `kspad.exe` (Win32 GUI app, no console): event loop, per-scratchpad state machine, window matching via `EnumWindows`, slide/fade animations, Komorebi event subscription
- **`src/cli/`** — `kspadc.exe` (console app): argument parsing, Named Pipe client

### Key modules

| File | Role |
|------|------|
| `daemon/daemon.cpp` | Main event loop, command dispatch |
| `daemon/scratchpad.cpp` | State machine: toggle → show/hide/focus/launch |
| `daemon/window_matcher.cpp` | `EnumWindows` callback matching by class/title/exe |
| `daemon/animation.cpp` | Slide + fade with EaseOutQuad at 60 FPS |
| `daemon/ipc_server.cpp` | Named Pipe server with overlapped I/O |
| `daemon/komorebi.cpp` | `komorebic subscribe-pipe` integration |
| `common/types.h` | All data structures: `Command`, `ScratchpadConfig`, `MatchSpec`, `PositionSpec`, enums |
| `common/winapi_helpers.cpp` | `SetForegroundWindowEx`, `CloakWindow`, DPI/monitor helpers |

### Conventions

- All code in `kspad` namespace
- UTF-8 internally, converted to wide strings at WinAPI boundaries
- Bool return codes + logging for error handling (no exceptions)
- Compiler defines: `UNICODE`, `_UNICODE`, `WIN32_LEAN_AND_MEAN`, `NOMINMAX`
- Links `dwmapi` for DWM cloaking

## Config

Runtime config: `~\.config\kspad\config.json` — defines scratchpads with match rules, position (pixels/percent/center), animation, and always-on-top.

Logs: `%LOCALAPPDATA%\kspad\kspad.log` — set `"log_level": "debug"` for verbose output.
