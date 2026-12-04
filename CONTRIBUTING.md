# Contributing to Klok

Thank you for your interest in contributing to **Klok**!

## Development Setup

Klok is built with C++17 and Qt 6 Quick using `qmake6` and `make` — no CMake or JavaScript toolchain is required.

### Prerequisites (Arch / Omarchy)

```sh
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-multimedia qt6-wayland gsfonts libnotify
```

### Build, Run & Test

```sh
# Compile the native binary (build/klok)
./bin/build

# Run locally
./build/klok

# Run the headless Qt Test suite
./bin/test

# Build and install the Arch package locally
./bin/install
```

## Architectural Guidelines

Klok follows the conventions of Omarchy's native desktop apps:

- **C++ owns state & logic** (`src/backend.{h,cpp}`, `src/theme.{h,cpp}`, `src/translator.{h,cpp}`). Keep `src/` flat and expose state cleanly via `Q_PROPERTY` / `Q_INVOKABLE`.
- **QML owns layout & interaction** (`src/*.qml`). Use `Shortcut` with `context: Qt.ApplicationShortcut` for keyboard bindings and respect `theme.accent`, `theme.accentForeground`, and `theme.radius`.
- **Zero compiler or QML warnings**: Verify builds compile cleanly with `-Wall -Wextra` and run with `QT_FORCE_STDERR_LOGGING=1` when modifying QML.
- **Keep tests isolated**: Unit tests run offscreen (`QT_QPA_PLATFORM=offscreen`) and pass `QTemporaryDir` paths for settings, themes, and language files so tests never touch user config.

## Adding or Updating Translations

1. Copy [src/i18n/pt-BR.json](src/i18n/pt-BR.json) to `src/i18n/<code>.json` using Omarchy's language code (e.g., `nl.json`, `pl.json`, `ko.json`).
2. Translate every value while preserving `%1` placeholders and brand names (`Klok`, `Omarchy`).
3. Register the file in [src/resources.qrc](src/resources.qrc).
4. Add a matching `Comment[<code>]=` entry in [pkgbuild/klok.desktop](pkgbuild/klok.desktop).
5. Run `./bin/test` and verify no strings clip in the UI.

## Pull Requests

- Keep commits short, focused, and imperative (e.g., `"Add snooze duration option"`).
- Run `./bin/build` and `./bin/test` before opening a pull request.
- Include screenshots for UI or layout changes.
- Never include proprietary assets (fonts, icons, or audio) — all bundled resources must be original or permissively licensed.
