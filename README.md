<div align="center">

<img src="docs/images/icon.png" alt="Klok icon" width="84" height="84" />

# Klok

**A minimal, responsive split-flap Clock, Timer, and Alarm app built natively for [Omarchy](https://omarchy.org/) Linux.**

[![Platform](https://img.shields.io/badge/platform-Omarchy%20%2F%20Arch%20Linux-111114?style=flat-square)](https://omarchy.org/)
[![Built With](https://img.shields.io/badge/built%20with-C%2B%2B17%20%2B%20Qt%206%20Quick-111114?style=flat-square)](https://www.qt.io/)
[![License: MIT](https://img.shields.io/badge/license-MIT-FFD60A?style=flat-square)](LICENSE)

**English** · [Português (BR)](docs/README.pt-BR.md)

</div>

<p align="center">
  <img src="docs/images/clock-dark.png" alt="Klok dark theme 24-hour flip clock" width="100%" />
</p>

---

## Highlights

- **24-hour split-flap display**: Condensed grotesque typography (`Nimbus Sans Narrow Bold`) rendered with Qt 6 GPU vector curves (`Text.CurveRendering`), smooth 3D flap transitions, in-card short date & weekday, and discreet bottom-right seconds.
- **Responsive to any screen or tile**: Scales proportionally from compact Hyprland tiles to ultrawide and 4K fullscreen displays, automatically switching to a stacked vertical layout on portrait viewports.
- **Clock, Timer, and Alarm in one focused window**:
  - **Clock**: Distraction-free 24h flip clock that auto-hides controls and pointer on idle.
  - **Timer**: Three-card `HH : MM : SS` countdown with quick presets (`1m`–`60m`), manual `H / M / S` steppers, and an expanded distraction-free countdown view with a live progress bar.
  - **Alarm**: Multiple persistent 24h alarms with optional labels, weekday recurrence, built-in soft harmonic chime (`Qt Multimedia`), desktop notifications (`notify-send`), and 5-minute snooze.
- **Light & Dark themes + live Omarchy integration**: One-click Sun/Moon toggle between dark and light flip-card palettes, synced live with Omarchy's accent color (`colors.toml`) and Hyprland's window corner rounding (`decoration:rounding`).
- **Instant `PT-BR` / `EN-US` language toggle**: Minimalist top-right globe button switches UI labels and in-card date/weekday formatting live (with automatic fallback to Omarchy's system language and bundled catalogs for 9 languages).
- **Keyboard-first**: Every action is reachable from the keyboard, with a `?` shortcuts overlay and zero external webviews or Electron overhead.

---

## Showcase

### Themes, Idle Mode & Localization

| Clean Idle Fullscreen (Dark) | Light Theme + `PT-BR` Localization |
| :---: | :---: |
| ![Clock idle dark](docs/images/clock-idle.png) | ![Clock light PT-BR](docs/images/clock-light-ptbr.png) |

### Timer Mode

| Presets & Manual Steppers | Running Countdown (Expanded + Progress Bar) |
| :---: | :---: |
| ![Timer setup](docs/images/timer-config.png) | ![Timer running](docs/images/timer-running.png) |

### Alarm Mode & Alert Overlay

| Persistent Alarms & Weekday Repeats | Active Alert (Chime + Notification + Snooze) |
| :---: | :---: |
| ![Alarm list](docs/images/alarm-list.png) | ![Alert overlay](docs/images/alert-overlay.png) |

### Responsive Portrait Layout & Keyboard Shortcuts

| Automatic Vertical Stacking (`420×800`) | Keyboard Shortcuts Overlay (`?`) |
| :---: | :---: |
| <img src="docs/images/clock-portrait.png" alt="Portrait stacked flip clock" width="240" /> | ![Shortcuts overlay](docs/images/shortcuts.png) |

---

## Installation

### Requirements

All dependencies are included by default in Omarchy. On standard Arch Linux, ensure the following packages are installed:

```sh
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-multimedia qt6-wayland gsfonts libnotify
```

### Build & Install as an Arch Package (Recommended)

Installing via `./bin/install` builds the native binary and installs the Arch package (`klok`), placing **Klok** directly in the Omarchy app launcher (`Super + Space`) and `/usr/bin/klok`:

```sh
git clone https://github.com/antrohub/klok.git
cd klok
./bin/install
```

### Build & Run Locally (Without Installing)

```sh
./bin/build
./build/klok
```

---

## Usage & Keyboard Shortcuts

- **Top-right utility icons**: Light/Dark theme (`Sun`/`Moon`), Language toggle (`Globe` `PT`/`EN`), Keyboard Shortcuts (`?`), and Fullscreen (`[ ]`).
- **Bottom floating dock**: Switch between **Clock**, **Timer**, and **Alarm**. A subtle accent dot indicates an active timer running in the background or enabled alarms.
- **Auto-hide**: In Clock mode (and while a Timer is actively running), the pointer and navigation controls fade away automatically after 2.4 seconds of inactivity and reappear on mouse movement.
- **Persistence**: Theme mode, display scale, chosen language, last timer duration, and alarms are saved automatically via `QSettings` (`~/.config/omarchy/klok.conf`).

| Key | Action |
| --- | --- |
| `1` / `2` / `3` | Switch between **Clock**, **Timer**, and **Alarm** |
| `Space` | Start/pause Timer, stop active alert, or toggle fullscreen |
| `F` / `F11` | Toggle fullscreen |
| `Esc` | Stop alert, close overlay/dialog, or exit fullscreen |
| `T` | Toggle Light / Dark theme |
| `L` | Toggle `PT-BR` / `EN-US` language |
| `+` / `-` | Increase / decrease display scale (`60%`–`125%`) |
| `0` | Reset display scale to `100%` |
| `?` | Show or hide Keyboard Shortcuts overlay |
| `Q` | Quit |

Double-clicking the clock display also toggles fullscreen.

---

## Project Structure

```text
klok.pro                qmake6 project file (single native binary)
bin/
  build                 Compiles build/klok via qmake6 + make
  test                  Compiles and runs Qt Test suite offscreen
  install               Builds and installs the Arch package (makepkg -fsi)
src/
  main.cpp              QGuiApplication + QML engine wiring
  backend.{h,cpp}       Clock ticker, Timer, Alarms, Snooze, Audio & Notifications
  theme.{h,cpp}         Live Omarchy colors.toml watcher & Hyprland rounding sync
  translator.{h,cpp}    Live Omarchy language watcher + in-app PT-BR/EN-US override
  Main.qml              Responsive window, top-right controls & bottom dock
  FlipCard.qml          Split-flap card with 3D rotation & in-card date/seconds
  TimerView.qml         Countdown view, presets, progress bar & H:M:S steppers
  AlarmView.qml         Alarm list & modal 24h alarm composer
  AlertOverlay.qml      Pulsing ring alert with Snooze and Stop controls
  ShortcutsOverlay.qml  Keyboard shortcuts modal (?)
  LineIcon.qml          Monochrome thin-stroke Canvas icon set
  chime.wav             Embedded harmonic bell chime
  i18n/*.json           Compiled-in translation catalogs
  resources.qrc         Qt resource bundle
tests/
  klok_tests.{pro,cpp}  Automated Qt Test suite
pkgbuild/
  PKGBUILD              Arch Linux package definition
  klok.desktop          Freedesktop launcher entry (localized)
  klok.svg              Pure-vector white-background app icon
docs/
  README.pt-BR.md       Brazilian Portuguese documentation
  images/               Showcase screenshots
```

### Running Tests

```sh
./bin/test
```

The test suite runs headlessly (`QT_QPA_PLATFORM=offscreen`) with isolated temporary directories and covers 24h time & date formatting, persistence, timer countdown & alert firing, alarm scheduling & snooze, Omarchy theme parsing, Hyprland rounding, and translation catalogs.

---

## References & Inspirations

Klok is an independent, clean-room open-source implementation with **no proprietary assets copied or redistributed**. Its visual design and engineering architecture were inspired by the following references:

- **[Fliqlo](https://fliqlo.com/)** (by Yuji Adachi / 9031) — Primary typographic and aesthetic inspiration for the condensed split-flap numerals, card proportions, and minimalist dark clock presentation.
- **[aflipclock.com](https://aflipclock.com/)** — Interface and interaction reference for in-card short date & weekday placement, discreet bottom-right seconds, light/dark theme styling, thin-stroke utility icons, and bottom Clock / Timer / Alarm navigation dock.
- **[Omarchy](https://omarchy.org/) & Omarchy Native Apps** ([Omacut](https://github.com/omacom-io/omacut), [Monologue](https://github.com/omacom/monologue), [Hype](https://github.com/omacom/hype), [Signed](https://github.com/omacom/signed) — MIT, David Heinemeier Hansson / Omacom) — Architecture pattern for single-binary C++/Qt Quick desktop apps, live `colors.toml` accent watching, `hyprctl` corner rounding sync, JSON translation catalogs, and Arch packaging.
- **[URW Base 35 — Nimbus Sans Narrow Bold](https://github.com/ArtifexSoftware/urw-base35-fonts)** (`gsfonts`) — Libre condensed grotesque typeface used for the split-flap numerals.
- **[Qt 6 & Qt Quick](https://www.qt.io/)** — Native Wayland UI toolkit, GPU vector curve text rendering, and `Qt Multimedia` audio playback.

---

## Contributing & Changelog

- Contributions, bug reports, and new translations are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md).
- Release history is tracked in [CHANGELOG.md](CHANGELOG.md).

## License

Released under the [MIT License](LICENSE).
