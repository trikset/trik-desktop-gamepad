[![CI](https://github.com/trikset/trik-desktop-gamepad/actions/workflows/main.yml/badge.svg?branch=master)](https://github.com/trikset/trik-desktop-gamepad/actions/workflows/main.yml)

# trik-desktop-gamepad

Desktop gamepad for TRIK robots -- keyboard-controlled pad and button commands
sent over TCP to the robot.

TRIK gamepad acts as a set of additional sensors for the robot, accessible from
TRIK Studio scripts. It has no intrinsic behavior -- you need a script or a
program like "remoteControl" from TRIK Studio examples to see it in action.

This is the desktop alternative to the Android trik-gamepad app, designed for
non-sensor desktops. Instead of physical pads, it maps keyboard keys (WASD,
arrows, 1-5) to the same protocol commands.

## Features

- Two control strategies: Standard (instant max values) and Accelerate (ramp-up)
- Left pad: W/A/S/D keys with diagonal combinations (W+A, W+D, S+A, S+D)
- Right pad: Arrow keys (Up, Down, Left, Right)
- Magic buttons 1-5 (single-shot edge, no release signal)
- Persistent TCP connection with automatic keepalive (3000ms) and reconnect
- Configurable host, port, and robot address via settings dialog
- HTTP MJPEG video streaming from robot camera (TCP socket + QImage, no Qt Multimedia)
- 5 video states: PLAYING, LOADING, RECONNECTING, UNAVAILABLE, DISABLED
- FPS counter overlay on video
- Screenshot to clipboard (Ctrl+I)

## Screenshot

<!-- TODO: Add screenshot of the gamepad window -->

## Building from source

### Prerequisites

- Qt 5.15 or later (qtbase, qtsvg, qtnetwork) — no Qt Multimedia needed
- C++17 compiler (GCC 9+, Clang 10+, MSVC 2019+)
- qmake

### Build

```bash
git clone https://github.com/trikset/trik-desktop-gamepad.git
cd trik-desktop-gamepad
qmake trikDesktopGamepad.pro CONFIG+=release
make -j$(nproc)
```

### Build with sanitizers (recommended for development)

```bash
cd .tmp/build
qmake CONFIG+=release CONFIG+=sanitize CONFIG+=sanitize-address CONFIG+=sanitize-undefined CONFIG+=tests /path/to/trikDesktopGamepad.pro
make -j$(nproc)
```

### Quick debug build

```bash
cd .tmp/build && qmake CONFIG+=debug /path/to/trikDesktopGamepad.pro && make -j$(nproc)
```

### MJPEG test server (for testing video without a robot)

```bash
cd .tmp
uv run mjpeg_server.py
# Then point gamepad at localhost:8080
```

### Run tests

```bash
cd tests
qmake tests.pro CONFIG+=release CONFIG+=testcase
make check -j$(nproc)
```

### Pre-commit checks

This project uses [pre-commit](https://pre-commit.com) to enforce code quality.
Install and run before every push:

```bash
# Install (one-time)
uv venv .venv && uv pip install pre-commit && .venv/bin/pre-commit install

# Run on all files (before push)
.venv/bin/pre-commit run --all-files
```

**Required before push:** full pre-commit run (including clang-tidy).
**Strongly recommended before any commit:** `SKIP=clang-tidy .venv/bin/pre-commit run`.
Most hooks auto-fix issues (trailing whitespace, EOF newlines, line endings,
C++ formatting, Markdown formatting, JSON formatting) — just re-run to verify
clean after fixes are applied.

Hooks: trailing-whitespace, end-of-file-fixer, check-yaml/JSON/XML, mixed-line-ending,
check-merge-conflict, detect-private-key, clang-format (auto-format C++),
mdformat (auto-format Markdown), clang-tidy (C++ lint, requires
`compile_commands.json` from `bear -- qmake ...`).

## Protocol

Commands are newline-terminated (`\n`) UTF-8 text sent over TCP to port 4444:

| Command            | Example            | Description                                          |
| ------------------ | ------------------ | ---------------------------------------------------- |
| `pad <id> <x> <y>` | `pad 1 0 100\n`    | Set pad position (-100..100). Id 1 = left, 2 = right |
| `pad <id> up`      | `pad 1 up\n`       | Release pad                                          |
| `btn <id> down`    | `btn 1 down\n`     | Magic button press (edge only, no release). Ids 1-5  |
| `keepalive <ms>`   | `keepalive 4000\n` | Heartbeat sent every 3000ms                          |

Full specification at [.tmp/gamepad-specs.md](.tmp/gamepad-specs.md).

## Language / i18n

Translations are compiled into the binary via `CONFIG += lrelease embed_translations`.
6 languages: Russian, English, French, German, Spanish, Vietnamese.
Language choice persists between runs (stored in QSettings).
Qt system dialogs also translated (qt\_\*.qm from Qt installation).

## Settings persistence

Gamepad and camera IP/port, language choice, and connection parameters are
stored in QSettings (platform-native format) and restored on next launch.
If saved settings exist, the app auto-connects on startup.

## Project structure

```
trik-desktop-gamepad
├── accelerateStrategy.cpp/h   -- Ramp-up pad response
├── connectForm.cpp/h/.ui      -- Connection settings dialog
├── connectionManager.cpp/h    -- TCP socket, keepalive, reconnect (worker thread)
├── gamepadForm.cpp/h/.ui      -- Main gamepad window + video integration
├── httpStream.cpp/h           -- HTTP MJPEG client (QTcpSocket GET)
├── mjpegParser.cpp/h          -- Multipart MJPEG frame extractor
├── standardStrategy.cpp/h     -- Instant pad response (WASD)
├── strategy.cpp/h             -- Abstract strategy interface
├── videoController.cpp/h      -- Video state machine, retry, timeout
├── videoWidget.cpp/h          -- Custom video display (QWidget, FPS, 5 states)
├── tests/                     -- 7 Qt Test suites
├── thirdparty/                -- Bundled dependencies
├── languages/                 -- 6 .ts translation sources
├── .qm/                       -- Compiled .qm translation files (embedded as qrc)
├── .tmp/mjpeg_server.py       -- MJPEG test server (scratch, gitignored)
└── .tmp/gamepad-specs.md      -- Protocol specification
```

## Contributing

Pull requests are welcome. Please:

1. Open an issue first for significant changes.
1. Follow the existing code style (see `.clang-format`).
1. Add tests for new functionality.
1. GPG-sign your commits.
1. Keep the README and protocol spec in sync with the code.

## License

Apache-2.0. See [LICENSE](LICENSE).

## Related projects

- [TRIK Studio](https://github.com/trikset/trik-studio) -- graphical programming environment for TRIK robots
- [trik-gamepad](https://github.com/trikset/trik-gamepad) -- Android gamepad app (reference protocol implementation)
