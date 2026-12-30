# AI Usage Visualizer

ESP32 touchscreen dashboard built with Arduino, PlatformIO, and LVGL 8.3, plus a native simulator for macOS and Linux. See the [README](README.md) for commands and structure.

## Languages

English and Brazilian Portuguese are both required. English comes first and is the default.

- Add every user-facing string to `TEXTS` in [src/i18n/text.h](src/i18n/text.h) with both translations and read it with `tr()`. This covers the display, the web form, serial messages meant for people, and simulator errors. `tools/wifi.py` and `tools/usage_api.py` keep their own `MESSAGES` tables under the same rule.
- Users choose the language. Keep the selector in the settings pages and in the web form, and keep the choice saved on the board.
- Update both versions of a document in the same change. English files live in the root and their translations live in `docs/pt-BR/` under the same name. Each one starts with a badge that links to the other. Issue forms use a `.pt-BR.yml` copy, and the pull request template holds both languages.
- Text on the display must use `bodyFont()` or `titleFont()`. Built-in LVGL fonts have no accented letters. If a new string needs a character missing from `src/ui/fonts/accents_*.c`, regenerate both files with the command in their header.
- Check that both translations fit the 320 × 240 layout.
- Run `make test` after changing any translation. It compares placeholders and looks for letters missing from the fonts.
- Write code, comments, commit messages, and this file in English. License texts stay in their original language.

## Changes

- `tools/usage_api.py` always runs in the background. Keep it light, use only the Python standard library, support Python 3.9, and run `make test` after changing it.
- Code in `src/ui`, `src/services/demo.*`, `src/services/screen.*`, `src/i18n`, and `src/platform/display.*` is shared by the firmware and the simulator. Run `make firmware` and `make simulator` after changing it.
- The simulator draws with `simulator/retina.cpp` on macOS and `simulator/retina_linux.cpp` on Linux. Keep both in step, and say which one you could not run.
- Boards download the firmware by the name set in `.github/workflows/release.yml` and `src/platform/update.cpp`. Keep both equal, and keep the flash layout, which only changes by USB.
- Keep credentials, usage data, and network details out of source, logs, screenshots, and issues.
- State only what was tested. Do not claim hardware support before it is validated on a physical board.
- Commit, push, or publish releases only when explicitly requested.
