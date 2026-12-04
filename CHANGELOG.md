# Changelog

All notable changes to **Klok** are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.2.0] - 2026-12-04

### Added
- **In-card date & discreet seconds**: Short date (`Dec 4` / `4 dez`) in the top-left of the hours card, full weekday (`Friday` / `Sexta-feira`) in the top-right of the minutes card, and discreet seconds in the bottom-right.
- **Light & Dark theme toggle**: One-click Sun/Moon button (`T` shortcut) switching between dark and light flip-card palettes while keeping Omarchy's live accent and Hyprland corner rounding.
- **Bottom navigation dock**: Quick switching between **Clock**, **Timer**, and **Alarm** (`1` / `2` / `3` shortcuts) with subtle active indicator dots.
- **Timer mode**: 3-card `HH : MM : SS` countdown, quick presets (`1 min`–`60 min`), manual `H / M / S` steppers, and expanded active countdown view with live progress bar.
- **Alarm mode**: Multiple persistent 24h alarms with optional labels, weekday repeat picker, enable/disable switches, built-in soft harmonic bell chime (`Qt Multimedia`), desktop notifications (`notify-send`), and pulsing alert overlay with 5-minute snooze.
- **One-click `PT-BR` / `EN-US` language switch**: Minimalist top-right globe button (`L` shortcut) updating UI strings and in-card date/weekday formatting live.
- **Minimalist monochrome icon set** (`LineIcon.qml`) matching thin-stroke aesthetic across top-right utility buttons and bottom dock.
- **GitHub open-source documentation**: Bilingual README (`README.md` + `docs/README.pt-BR.md`), `CONTRIBUTING.md`, `CHANGELOG.md`, and showcase screenshots in `docs/images/`.

### Changed
- Standardized the clock display to always use 24-hour format with discreet in-card seconds.
- Redesigned the launcher icon (`pkgbuild/klok.svg`) as a pure-vector white-background rounded tile with a centered dark split-flap card (`10`).
- Updated `pkgbuild/PKGBUILD` to include `qt6-multimedia` as a runtime dependency.

## [0.1.0] - 2026-12-04

### Added
- Initial native C++17 / Qt 6 Quick split-flap desktop clock for Omarchy.
- Condensed grotesque typography (`Nimbus Sans Narrow Bold`) with 3D flip-flap animation and automatic horizontal/portrait responsive scaling.
- Live Omarchy `colors.toml` theme watching, Hyprland `decoration:rounding` sync, and Omarchy language catalog support.
- Arch Linux `PKGBUILD`, desktop entry, unit test suite (`./bin/test`), and build/install scripts (`./bin/build`, `./bin/install`).
