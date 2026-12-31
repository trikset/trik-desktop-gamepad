# PROJECT KNOWLEDGE BASE

**Generated:** 2026-12-30
**Stack:** C++17, Qt 5.15+, qmake

## OVERVIEW

Desktop gamepad for TRIK robots — keyboard commands sent over TCP.
Maps WASD/arrows/1-5 to pad/button protocol. Video via custom HTTP MJPEG
streaming pipeline (QTcpSocket + QImage::loadFromData).

## STRUCTURE

```
root/
├── *.cpp/*.h             # 10 source pairs + main.cpp, flat in root
├── tests/                 # 7 test suites (Qt Test), 1 orphaned
├── thirdparty/            # SingleApplication submodule
├── images/                # 25 UI assets (buttons, arrows, icons, loading.gif, noVideoSign.png)
├── fonts/                 # Bundled FreeMono font + generation script
├── languages/             # 6 Qt .ts translations (ru,en,fr,de,es,vi)
├── .github/               # CI workflows (GitHub Actions + AppVeyor)
├── .devcontainer/         # VS Code dev container
├── .pre-commit-config.yaml
├── .clang-format / .clang-tidy / .clazy
├── trikDesktopGamepad.pro / .pri
├── .omo/                  # Planning artifacts (boulder, plans, notepads, evidence)
├── .tmp/                  # Build output + scratch (gitignored)
└── vera++/                # Legacy style checker
```

## WHERE TO LOOK

| Task                | File(s)                     | Notes                                        |
| ------------------- | --------------------------- | -------------------------------------------- |
| Protocol format     | `strategy.h/.cpp`           | Abstract interface, `commandPrepared` signal |
| WASD handling       | `standardStrategy.cpp/.h`   | Instant pad response                         |
| Ramp-up handling    | `accelerateStrategy.cpp/.h` | Timer-based acceleration                     |
| TCP connection      | `connectionManager.cpp/.h`  | Socket, keepalive, reconnect (worker thread) |
| Main window         | `gamepadForm.cpp/.h/.ui`    | Event filter, UI layout, video integration   |
| Settings dialog     | `connectForm.cpp/.h/.ui`    | Host/port/transport config                   |
| Entry point         | `main.cpp`                  | SingleApplication setup                      |
| HTTP video client   | `httpStream.cpp/.h`         | QTcpSocket GET client, response head parsing |
| MJPEG parser        | `mjpegParser.cpp/.h`        | Multipart/x-mixed-replace frame extractor    |
| Video state machine | `videoController.cpp/.h`    | Owns HttpStream+MjpegParser, retry/timeout   |
| Video display       | `videoWidget.cpp/.h`        | QWidget paintEvent, FIT scaling, FPS overlay |

## CONVENTIONS (project-specific)

- **Flat source layout**: all .cpp/.h at root, no src/ dir
- **`#pragma once`** exclusively (no #ifndef guards)
- **m-prefixed members**: `mSocket`, `mPressedKeys` — but `strategy`, `connectionManager`, `controlButtonsHash` lack it (pre-existing)
- **`Q_EMIT`** macro (not `emit`)
- **PMF connect** style: `connect(&a, &Class::signal, ...)` — never `SIGNAL()`/`SLOT()`
- **`Q_DISABLE_COPY`** on most classes
- **8-wide tabs** (AlignWithSpaces), 120 columns, Allman braces
- **`private slots:` / `private Q_SLOTS:`** both appear (inconsistent)
- **`Q_UNREACHABLE()`** with dead `return` after it in Strategy::getStrategy
- **Apache 2.0 license header** on new files: `Copyright 2026 Iakov Kirilenko`
- **`target_wrapper.sh`** in root — sets LD_LIBRARY_PATH for test runs
- **`.pri` file** lists sources in alphabetical order, uses `$$PWD/` prefix
- **`.qrc` resources** loaded via `:/images/...` paths
- **Translations**: embedded as qrc resources via `CONFIG += lrelease embed_translations`
- **QSettings**: stores language, camera/gamepad IP/port, auto-restored on startup
- **URL construction**: user enters IP:port, code appends `/?action=stream` internally
- **TCP NoDelay**: `LowDelayOption` set on gamepad socket for no-buffer sends

## VIDEO PIPELINE ARCHITECTURE

```
gamepadForm
  └── VideoController (owns both below, retry/timeout state machine)
        ├── HttpStream (QTcpSocket → HTTP GET → response body)
        └── MjpegParser (multipart boundary → JPEG frames)
              └── QImage::loadFromData() → frame
                    └── VideoWidget (QWidget paintEvent + FPS + 5 states)
```

- 5 states: DISABLED, LOADING, PLAYING, RECONNECTING, UNAVAILABLE
- VideoController emits `frameReady(QImage)` → VideoWidget::showFrame()
- `startConnection` signal → gamepadForm calls `startStream()`
- `onControlConnected()` resets video state when control socket reconnects
- No Qt Multimedia dependency — replaced with custom pipeline
- `loading.gif` for LOADING/RECONNECTING, `noVideoSign.png` for UNAVAILABLE/DISABLED

## ANTI-PATTERNS

- **testSanity/** exists without a .pro file — orphaned, not built by tests.pro
- **`mMyNewConnectForm`** in ConnectForm — unusual double m-prefix
- **License boilerplate** in every file — varying copyright holders (CyberTech 2015 vs Iakov 2026)
- **Two UI files** mix Designer-generated XML with hand-written code
- **VideoController::onRetryTimeout** emits `startConnection` but does NOT call `startStream()` directly — the gamepadForm lambda reads current settings from QSettings and calls `startStream()`
- **MjpegParser is single-shot**: `start()` calls `readAll()` and processes once — no incremental/resumable parsing. Each `start()` call should get fresh data.
- **connectionManager** runs in a worker thread; all video objects live in GUI thread. Cross-thread boundary crossed only via queued signal-slot.
- **connectionManager socket**: created lazily in `reconnectToHost()`, not in constructor — avoids QSocketNotifier thread affinity issues
- **Qt system translations**: loaded via `mQtTranslator` from `QLibraryInfo::TranslationsPath`

## COMMANDS

```bash
# Local build with sanitizers (mandatory before commit)
cd .tmp/build
qmake CONFIG+=release CONFIG+=ccache CONFIG+=force_debug_info CONFIG+=sanitizer CONFIG+=sanitize_address CONFIG+=sanitize_undefined CONFIG+=tests /path/to/trikDesktopGamepad.pro
make -j$(nproc) 2>&1 | tee .tmp/build.log
# Note: -Werror is in trikDesktopGamepad.pro line 21 — all compiler warnings are errors

# Quick debug build (no sanitizers)
cd .tmp/build && qmake CONFIG+=debug CONFIG+=ccache /path/to/trikDesktopGamepad.pro && make -j$(nproc)

# Generate compile_commands.json for clang-tidy / clangd
cd .tmp/build
bear -- make -j$(nproc) 2>&1 | tee .tmp/bear.log
ln -sf .tmp/build/compile_commands.json /path/to/project/root/compile_commands.json

# Run tests (QT_FATAL_WARNINGS turns Qt warnings into errors — mandatory;
# known: IBus/Wayland QSocketNotifier false-positive during QApplication ctor
# causes SIGABRT under this flag; tests pass without it)
cd /path/to/project/root/tests
qmake tests.pro CONFIG+=release CONFIG+=testcase CONFIG+=ccache CONFIG+=force_debug_info CONFIG+=sanitizer CONFIG+=sanitize_address CONFIG+=sanitize_undefined
QT_FATAL_WARNINGS=1 make check -j$(nproc) 2>&1 | tee .tmp/tests.log

# Run single test suite
cd tests/testHttpStream && ./target_wrapper.sh ./testHttpStream

# Pre-commit (skip clang-tidy, no compile_commands.json in CI)
SKIP=clang-tidy .venv/bin/pre-commit run --all-files

# Python MJPEG test server (scratch, gitignored)
cd .tmp && uv run mjpeg_server.py

# Long-running commands: always pipe to tee
Any command that may take >1 second (builds, tests, clang-tidy, bear, etc.) MUST be piped to tee:
  command 2>&1 | tee .tmp/<tool-call-log>.log
This preserves output for review even if the terminal scrolls.
```

## NOTES

- No `CONFIG += c++17` in .pro — compiler picks latest
- `lsan.supp` / `ubsan.supp` — sanitizer suppressions for CI
- `make check` runs Qt's test harness, each test is a standalone binary
- No runtime UI tests exist (connectForm, gamepadForm rendering untested)
- `compile_commands.json` generated via `bear -- make` — qmake has no built-in flag (Qt 5.15 limitation)
- `.tmp/` is gitignored — contains build output, scratch scripts, worktrees
- Test `.pro` files reference root sources via `$$PWD/../../`
- `tests.pro` includes all 7 test subdirs — add new test suite there
- Tests that need real TCP: testHttpStream uses MockHttpServer on ephemeral port
- Tests that need timers: testVideoController uses QTRY_VERIFY with generous timeouts (7s for 5s intervals)
- `httpStream.cpp` removed `QTimer::singleShot(60ms)` — now emits `bodyReady()` immediately
- No hardcoded timing in tests — use QSignalSpy + QTRY_VERIFY, not `QTest::qWait(n)`
- Qt system dialog translations loaded via `mQtTranslator` in `changeLanguage()`
- `lrelease embed_translations` in .pro compiles .ts → .qm and embeds as qrc
- `.qm/` directory is gitignored, regenerated by qmake
