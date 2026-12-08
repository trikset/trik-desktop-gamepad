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

## Screenshot

<!-- TODO: Add screenshot of the gamepad window -->

## Building from source

### Prerequisites

- Qt 5.15 or later (qtbase, qtsvg)
- C++17 compiler (GCC 9+, Clang 10+, MSVC 2019+)
- qmake

### Build

```bash
git clone https://github.com/trikset/trik-desktop-gamepad.git
cd trik-desktop-gamepad
qmake trikDesktopGamepad.pro CONFIG+=release
make -j$(nproc)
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

## Project structure

```
trik-desktop-gamepad
├── accelerateStrategy.cpp/h   -- Ramp-up pad response
├── connectForm.cpp/h/.ui      -- Connection settings dialog
├── connectionManager.cpp/h    -- TCP socket, keepalive, reconnect
├── gamepadForm.cpp/h/.ui      -- Main gamepad window
├── standardStrategy.cpp/h     -- Instant pad response (WASD)
├── strategy.cpp/h             -- Abstract strategy interface
├── tests/                     -- Qt Test suites
├── thirdparty/                -- Bundled dependencies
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
