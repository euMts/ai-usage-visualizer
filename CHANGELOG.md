[![Português](https://img.shields.io/badge/lang-pt--BR-green)](docs/pt-BR/CHANGELOG.md)

# Changelog

This file records notable changes to AI Usage Visualizer.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and releases use [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.4.0] - 2026-12-30

### Added

- Browser page for the usage API, open only on the computer that runs it.
- Usage API for Windows, started by Task Scheduler. Not tried on a real computer yet.

## [0.3.1] - 2026-12-30

### Fixed

- Inverted colors on the ESP32-2432S028R display.

## [0.3.0] - 2026-12-30

### Added

- Firmware version on the home screen.

## [0.2.0] - 2026-12-30

### Added

- Automatic check for new versions, with a notice on the home screen that opens the update page.

### Changed

- The update and hotspot pages traded places in the settings.

## [0.1.0] - 2026-12-29

### Added

- Touchscreen dashboard with 5-hour and weekly usage for Claude Code and OpenAI Codex.
- Firmware for the ESP32-2432S028R, with the orientation, colors, and touch limits measured on one board.
- Wi-Fi setup by the board's own hotspot, USB with `.env`, or microSD, a web settings form, and API polling.
- Settings pages for the network, hotspot, screen, rotation, and board details.
- Firmware updates over Wi-Fi from GitHub Releases, started on the settings page.
- Lightweight usage API for macOS and Linux that runs in the background.
- Native simulator for macOS and Linux with demo scenarios.
- English and Brazilian Portuguese interface, with a saved language choice on the board.
- Firmware version on the serial monitor at startup.
- Contribution, security, and license documentation in both languages.
