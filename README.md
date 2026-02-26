# kspad - Komorebi Scratchpads

A scratchpad manager for Windows that integrates with [Komorebi](https://github.com/LGUG2Z/komorebi), inspired by [hyprscratch](https://github.com/hyprwm/contrib) for Hyprland. Toggle any window as a floating scratchpad with a single hotkey — show, hide, reposition, and animate windows on demand.

## Overview

kspad allows you to define named scratchpads that can be toggled with a hotkey. Each scratchpad is a regular window (terminal, browser, chat app, etc.) that kspad manages — showing it at a specific position and size when you need it, and hiding it completely when you don't.

**Key behaviors:**
- Press the hotkey once: the scratchpad appears, sized and positioned exactly as configured
- Press it again while the scratchpad is focused: it hides
- Press it again while the scratchpad is visible but unfocused: it gets focused (not hidden)
- If the application is not running, kspad launches it automatically

## Features

- **Toggle windows** — show/hide any window with a single command
- **Auto-launch** — if the target application is not running, kspad starts it via `CreateProcess`
- **Precise positioning** — define position and size in pixels, percentages, or `center`
- **Multi-monitor** — target the active monitor (where the cursor is), the primary monitor, or a specific monitor by index
- **Animations** — smooth slide (up/down/left/right) and fade transitions with configurable duration and EaseOutQuad easing
- **Always on top** — scratchpads float above all other windows
- **Komorebi integration** — subscribes to Komorebi events; add float rules so scratchpads are never tiled
- **whkd integration** — invoke `kspadc` from whkd keybindings for hotkey-driven workflow
- **Hot reload** — change `config.json` and run `kspadc reload` without restarting the daemon
- **JSON config** — single configuration file for all scratchpads

## Architecture

kspad uses a daemon + CLI architecture communicating over a Windows Named Pipe (`\\.\pipe\kspad`):

```
 whkd hotkey
      |
      v
  kspadc.exe  ──── Named Pipe ────  kspad.exe (daemon)
  (CLI client)                       (background process)
                                          |
                                     ┌────┴────┐
                                     │ Window   │
                                     │ Manager  │
                                     │ (WinAPI) │
                                     └────┬────┘
                                          |
                                  ┌───────┼───────┐
                                  v       v       v
                              ShowWindow  SetWindowPos  CreateProcess
                              SW_HIDE     HWND_TOPMOST  (auto-launch)
```

**Why a daemon?**
- Holds window handles (HWNDs) in memory — no stale state between invocations
- Serializes commands — no race conditions when hotkeys fire rapidly
- Polls for newly launched windows — handles the `CreateProcess` → window-appears delay
- Subscribes to Komorebi events in real time

**Executables:**

| Binary | Description |
|--------|-------------|
| `kspad.exe` | Background daemon (Win32 GUI app, no console window) |
| `kspadc.exe` | CLI client (console app, fire-and-forget from whkd) |

## Requirements

- Windows 10 or 11
- [Komorebi](https://github.com/LGUG2Z/komorebi) (tiling window manager)
- [whkd](https://github.com/LGUG2Z/whkd) (hotkey daemon, optional but recommended)
- [GCC/MinGW](https://scoop.sh/#/apps?q=gcc) (g++ 13+ with C++17 support)
- [CMake](https://scoop.sh/#/apps?q=cmake) (3.20+)
- [Make](https://scoop.sh/#/apps?q=make) (GNU Make)

All build dependencies can be installed via [Scoop](https://scoop.sh/):

```powershell
scoop install gcc cmake make
```

## Installation

### Automatic (recommended)

```powershell
git clone https://github.com/your-user/komorebi-scratchpads.git
cd komorebi-scratchpads
.\install.ps1
```

The install script:
1. Checks and installs build dependencies (gcc, cmake, make) via Scoop
2. Builds the project with CMake + MinGW
3. Copies `kspad.exe` and `kspadc.exe` to `~\.local\bin\`
4. Adds `~\.local\bin\` to the user PATH (if not already there)
5. Creates a default `config.json` at `~\.config\kspad\config.json` (if it doesn't exist)

### Manual

```powershell
git clone https://github.com/your-user/komorebi-scratchpads.git
cd komorebi-scratchpads

cmake -B build -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM=make
cmake --build build

# Copy binaries to a directory in your PATH
copy build\kspad.exe  $env:USERPROFILE\.local\bin\
copy build\kspadc.exe $env:USERPROFILE\.local\bin\

# Create config
mkdir $env:USERPROFILE\.config\kspad -Force
copy config.example.json $env:USERPROFILE\.config\kspad\config.json
```

## Usage

### Starting the daemon

```powershell
# Start in background (no console window)
Start-Process kspad -WindowStyle Hidden

# Or with a custom config path
Start-Process kspad -ArgumentList "--config C:\path\to\config.json" -WindowStyle Hidden
```

### CLI commands

```
kspadc <command> [name]
```

| Command | Description |
|---------|-------------|
| `kspadc toggle <name>` | Toggle a scratchpad (show/hide/focus) |
| `kspadc show <name>` | Force show a scratchpad |
| `kspadc hide <name>` | Force hide a scratchpad |
| `kspadc hide-all` | Hide all visible scratchpads |
| `kspadc status <name>` | Print scratchpad status as JSON |
| `kspadc status-all` | Print all scratchpads status as JSON |
| `kspadc reload` | Reload configuration from disk |
| `kspadc quit` | Stop the daemon |

### Toggle behavior

The `toggle` command follows this logic:

```
Is the window cached and valid?
├─ No → Search for it (EnumWindows)
│       ├─ Found → Treat as Hidden
│       └─ Not found → Launch the application (CreateProcess)
│
└─ Yes → Check current state:
         ├─ Hidden → Show (position, animate, focus)
         ├─ Visible + Focused → Hide (animate, cloak)
         └─ Visible + Unfocused → Focus (bring to front)
```

This means pressing the hotkey repeatedly cycles between showing and hiding, but if you switch focus to another window and press the hotkey again, it brings the scratchpad back to focus without hiding it first.

## Configuration

Configuration file location: `~\.config\kspad\config.json`

### Full example

```json
{
  "general": {
    "animation_duration_ms": 150,
    "animation_style": "none",
    "log_level": "info"
  },
  "scratchpads": {
    "terminal": {
      "command": "wezterm-gui.exe",
      "args": ["start", "--class", "scratchpad-terminal"],
      "match": {
        "kind": "class",
        "value": "org.wezfurlong.wezterm",
        "strategy": "equals"
      },
      "position": {
        "x": "5%",
        "y": "5%",
        "width": "90%",
        "height": "45%",
        "monitor": "active"
      },
      "animation": {
        "style": "slide_down",
        "duration_ms": 150
      },
      "always_on_top": true
    },
    "whatsapp": {
      "command": "explorer.exe",
      "args": ["shell:AppsFolder\\5319275A.WhatsAppDesktop_cv1g1gvanyjgm!App"],
      "match": {
        "kind": "exe",
        "value": "WhatsApp.Root.exe",
        "strategy": "equals"
      },
      "position": {
        "x": "center",
        "y": "center",
        "width": "1200",
        "height": "800",
        "monitor": "active"
      },
      "animation": {
        "style": "fade",
        "duration_ms": 150
      },
      "always_on_top": true
    },
    "gemini": {
      "command": "C:\\Program Files\\Google\\Chrome\\Application\\chrome_proxy.exe",
      "args": ["--profile-directory=Default", "--app-id=caidcmannjgahlnbpmidmiecjcoiiigg"],
      "match": {
        "kind": "title",
        "value": "Gemini",
        "strategy": "contains"
      },
      "position": {
        "x": "center",
        "y": "center",
        "width": "1200",
        "height": "800",
        "monitor": "active"
      },
      "animation": {
        "style": "fade",
        "duration_ms": 150
      },
      "always_on_top": true
    }
  }
}
```

### General settings

| Field | Type | Default | Description |
|-------|------|---------|-------------|
| `animation_duration_ms` | int | `150` | Default animation duration in milliseconds |
| `animation_style` | string | `"none"` | Default animation style for all scratchpads |
| `log_level` | string | `"info"` | Log verbosity: `"debug"`, `"info"`, `"warn"`, `"error"` |

### Scratchpad settings

Each key under `"scratchpads"` is a named scratchpad. The name is used in CLI commands (e.g., `kspadc toggle terminal`).

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `command` | string | yes | Path or name of the executable to launch |
| `args` | string[] | no | Command-line arguments passed to the executable |
| `match` | object | yes | How to find the window (see [Window matching](#window-matching)) |
| `position` | object | no | Where and how large the window should be (see [Position](#position)) |
| `animation` | object | no | Per-scratchpad animation override (see [Animation](#animation)) |
| `always_on_top` | bool | no | Keep the window above all others (default: `true`) |

### Window matching

The `match` object tells kspad how to identify the target window among all open windows.

| Field | Values | Description |
|-------|--------|-------------|
| `kind` | `"class"`, `"title"`, `"exe"` | What window property to match against |
| `value` | string | The value to match |
| `strategy` | `"equals"`, `"contains"`, `"startswith"` | How to compare (default: `"equals"`) |

**Match kinds:**

- **`class`** — matches the Win32 window class name (e.g., `"org.wezfurlong.wezterm"`, `"CabinetWClass"`). Most reliable for native apps. Use tools like Spy++ or `Get-Process` to find class names.
- **`title`** — matches the window title text. Useful for Chrome PWAs that share the same exe/class but have distinct titles.
- **`exe`** — matches the executable filename (e.g., `"WhatsApp.Root.exe"`, `"spotify.exe"`). Good for apps with unique process names.

**Finding window properties:**

```powershell
# Find exe name
(Get-Process <name>).Path

# Find window title
Get-Process | Where-Object { $_.MainWindowTitle -ne "" } | Select-Object ProcessName, MainWindowTitle

# Find window class (requires a helper)
# Use Spy++ (Visual Studio), or check Komorebi logs
```

### Position

The `position` object defines where the scratchpad window appears and its size.

| Field | Values | Description |
|-------|--------|-------------|
| `x` | `"center"`, `"N%"`, `"N"` | Horizontal position |
| `y` | `"center"`, `"N%"`, `"N"` | Vertical position |
| `width` | `"N%"`, `"N"` | Window width |
| `height` | `"N%"`, `"N"` | Window height |
| `monitor` | `"active"`, `"primary"`, `"N"` | Which monitor to use |

**Value formats:**

| Format | Example | Description |
|--------|---------|-------------|
| `"center"` | `"center"` | Centers the window on that axis |
| `"N%"` | `"90%"` | Percentage of the monitor work area |
| `"N"` | `"1200"` | Absolute pixels |

**Monitor options:**

| Value | Description |
|-------|-------------|
| `"active"` | The monitor where the mouse cursor is (default) |
| `"primary"` | The primary monitor |
| `"0"`, `"1"`, ... | Monitor by index (0-based) |

**Position examples:**

```jsonc
// Quake-style dropdown (top of screen, full width)
{ "x": "0%", "y": "0%", "width": "100%", "height": "45%" }

// Centered overlay
{ "x": "center", "y": "center", "width": "1200", "height": "800" }

// Bottom-right corner
{ "x": "60%", "y": "55%", "width": "40%", "height": "45%" }

// Left half of screen
{ "x": "0%", "y": "0%", "width": "50%", "height": "100%" }
```

### Animation

Each scratchpad can have its own animation, or inherit from the global `general` settings.

| Field | Values | Description |
|-------|--------|-------------|
| `style` | see below | Animation type |
| `duration_ms` | int | Duration in milliseconds |

**Animation styles:**

| Style | Description |
|-------|-------------|
| `"none"` | Instant show/hide (no animation) |
| `"fade"` | Alpha fade in/out |
| `"slide_down"` | Slides in from above (quake-style dropdown) |
| `"slide_up"` | Slides in from below |
| `"slide_left"` | Slides in from the right |
| `"slide_right"` | Slides in from the left |

All slide animations use **EaseOutQuad** easing for a smooth, natural feel at 60 FPS.

## Komorebi integration

Scratchpad windows should be configured as floating in Komorebi so they are not tiled. Add matching rules to `floating_applications` in your `komorebi.json`:

```json
{
  "floating_applications": [
    {
      "kind": "Exe",
      "id": "WhatsApp.Root.exe",
      "matching_strategy": "Equals"
    },
    {
      "kind": "Title",
      "id": "Gemini",
      "matching_strategy": "Contains"
    },
    {
      "kind": "Title",
      "id": "Perplexity",
      "matching_strategy": "Contains"
    }
  ]
}
```

After editing, reload Komorebi:

```powershell
komorebic reload-configuration
```

kspad also subscribes to Komorebi events via `komorebic subscribe-pipe` to react to window destruction and other events. This happens automatically when the daemon starts.

## whkd integration

Add keybindings to `~\.config\whkdrc` to toggle scratchpads. Since whkd uses PowerShell as its shell (`.shell pwsh`), simply call `kspadc` directly:

```
# Scratchpads
f24 + z               : kspadc toggle whatsapp
f24 + g               : kspadc toggle gemini
f24 + p               : kspadc toggle perplexity
f24 + grave            : kspadc toggle terminal
f24 + escape           : kspadc hide-all
```

> **Note:** `f24` is the Super key remapped via Komorebi. Replace with your modifier as needed.

After editing, reload whkd (e.g., `Alt + O` if you have that binding configured).

## Auto-start

### With Komorebi (recommended)

Add kspad to your PowerShell functions that manage Komorebi:

```powershell
function komorebi-start {
    komorebic start --whkd
    Start-Process kspad -WindowStyle Hidden
}

function komorebi-stop {
    Get-Process kspad -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
    komorebic stop --whkd
}

function komorebi-restart {
    komorebi-stop
    Start-Sleep -Seconds 1
    komorebi-start
}
```

### Windows Startup

The install script creates a shortcut at `Shell:Startup\kspad.lnk`. You can also create one manually:

```powershell
$ws = New-Object -ComObject WScript.Shell
$lnk = $ws.CreateShortcut("$env:APPDATA\Microsoft\Windows\Start Menu\Programs\Startup\kspad.lnk")
$lnk.TargetPath = "$env:USERPROFILE\.local\bin\kspad.exe"
$lnk.WindowStyle = 7  # Minimized
$lnk.Save()
```

## Logs

The daemon writes logs to:

```
%LOCALAPPDATA%\kspad\kspad.log
```

Set `"log_level": "debug"` in config for verbose output. Useful for troubleshooting window matching issues.

Example log output:

```
[2026-02-26 07:52:54.349] [INFO ] === kspad daemon starting ===
[2026-02-26 07:52:54.349] [INFO ] Config path: C:\Users\diogo\.config\kspad\config.json
[2026-02-26 07:52:54.349] [INFO ] Added scratchpad: whatsapp
[2026-02-26 07:52:54.349] [INFO ] Added scratchpad: gemini
[2026-02-26 07:52:54.350] [INFO ] IPC server listening on \\.\pipe\kspad
[2026-02-26 07:52:54.373] [INFO ] Komorebi integration initialized, waiting for events
[2026-02-26 07:52:54.373] [INFO ] Daemon initialized with 5 scratchpad(s)
[2026-02-26 07:52:55.370] [INFO ] [whatsapp] Found existing window
[2026-02-26 07:52:55.370] [INFO ] [whatsapp] Showing scratchpad
[2026-02-26 07:52:56.688] [INFO ] [whatsapp] Hiding scratchpad
```

## Project structure

```
komorebi-scratchpads/
  CMakeLists.txt              # Build configuration (CMake + MinGW)
  install.ps1                 # Installation script
  config.example.json         # Example configuration
  README.md
  .gitignore
  src/
    common/                   # Shared code between daemon and CLI
      types.h                 # Data structures (Command, Response, configs, enums)
      json.hpp                # nlohmann/json single-header library (vendored, MIT)
      logging.h / .cpp        # File + stderr logging with timestamps
      winapi_helpers.h / .cpp # SetForegroundWindowEx, DPI, monitor helpers, CloakWindow
    daemon/                   # kspad.exe — background daemon
      main.cpp                # WinMain entry point, --config flag parsing
      daemon.h / .cpp         # Event loop (WaitForMultipleObjects), command dispatch
      scratchpad.h / .cpp     # Per-scratchpad state machine (toggle/show/hide/launch)
      window_matcher.h / .cpp # EnumWindows-based window discovery (class/title/exe)
      config.h / .cpp         # JSON config parser
      ipc_server.h / .cpp     # Named Pipe server with overlapped I/O
      animation.h / .cpp      # Slide and fade animations (EaseOutQuad, 60 FPS)
      komorebi.h / .cpp       # Komorebi event subscription, komorebic command execution
    cli/                      # kspadc.exe — command-line client
      main.cpp                # Argument parsing, usage help
      ipc_client.h / .cpp     # Named Pipe client (connect, send, receive)
```

## WinAPI functions used

| Function | Purpose |
|----------|---------|
| `EnumWindows` | Iterate all top-level windows to find scratchpad targets |
| `GetClassName` / `GetWindowText` | Read window class name and title for matching |
| `QueryFullProcessImageName` | Get executable path from a window's process |
| `SetWindowPos` | Position, resize, set Z-order (`HWND_TOPMOST`) |
| `ShowWindow` | Hide (`SW_HIDE`) and show (`SW_SHOW` / `SW_RESTORE`) windows |
| `SetForegroundWindow` + `AttachThreadInput` | Force focus to a background window |
| `SetLayeredWindowAttributes` | Alpha transparency for fade animations |
| `CreateProcess` + `WaitForInputIdle` | Launch applications and wait for initialization |
| `CreateNamedPipe` / `ConnectNamedPipe` | IPC between daemon and CLI |
| `WaitForMultipleObjects` | Single-threaded event loop (pipe events + timeout for polling) |
| `GetMonitorInfo` / `MonitorFromPoint` | Multi-monitor work area resolution |

## Troubleshooting

### "cannot connect to kspad daemon (is it running?)"

The daemon is not running. Start it with:

```powershell
Start-Process kspad -WindowStyle Hidden
```

### Scratchpad doesn't show / wrong window is matched

1. Set `"log_level": "debug"` in config and run `kspadc reload`
2. Check `%LOCALAPPDATA%\kspad\kspad.log` for matching details
3. Verify the match kind/value/strategy matches the target window:
   ```powershell
   Get-Process | Where-Object { $_.MainWindowTitle -ne "" } | Select-Object ProcessName, MainWindowTitle
   ```

### Window doesn't resize to configured dimensions

Some applications enforce minimum/maximum window sizes. kspad applies the configured size after all animations complete via a final `SetWindowPos` call. If the window still doesn't match, the application itself is overriding the size.

### Scratchpad gets tiled by Komorebi

Add a matching `floating_applications` rule to your `komorebi.json` and reload:

```powershell
komorebic reload-configuration
```

### whkd hotkey doesn't work

1. Ensure `kspadc.exe` is in your PATH (run `kspadc` in a terminal to verify)
2. Reload whkd after editing `whkdrc`
3. Ensure the daemon is running

## License

MIT
