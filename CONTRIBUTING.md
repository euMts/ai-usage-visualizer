[![Português](https://img.shields.io/badge/lang-pt--BR-green)](docs/pt-BR/CONTRIBUTING.md)

# Contributing to AI Usage Visualizer

By participating, you agree to follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Report bugs and suggest features

Search the [existing issues](https://github.com/euMts/ai-usage-visualizer/issues) first, then use the bug or feature form. Ask questions in [Discussions](https://github.com/euMts/ai-usage-visualizer/discussions). You can write in English or Portuguese.

Report vulnerabilities through the [security policy](SECURITY.md). Keep API keys, Wi-Fi credentials, usage data, and network addresses out of public issues, photos, and logs.

## Submit a change

1. Fork the repository and create a branch from `main`.
2. Follow the [README](README.md) to install the tools. Keep the change focused and match the style of nearby code.
3. Run `make firmware`, `make simulator`, and `make test`. None of them needs a board. The simulator runs on macOS and Linux, and CI builds it on both.
4. Update the interface text and documentation in English and Brazilian Portuguese when they change. If you know only one language, say so in the pull request and ask for help with the other.
5. Open a pull request against `main` with a short description and the checks you ran.

CI must pass and review conversations must be resolved before the merge. Each pull request becomes one commit on `main`, so write its title in English as an imperative sentence, such as "Add a hotspot page".

Write code comments and commit messages in English.

## Translate

| Text | Place |
| --- | --- |
| Display, web form, and simulator | `TEXTS` in `src/i18n/text.h` |
| Terminal commands | `MESSAGES` in `tools/wifi.py` and `tools/usage_api.py` |
| Documents | English in the root, Portuguese in `docs/pt-BR/` under the same name |

To add interface text, write one line with both languages and read it with `tr(Text::Name)`:

```cpp
X(Restart, "Restart", "Reiniciar") \
```

- An entry without one of the languages does not compile. `make test` finds empty text, placeholders such as `%s` that differ between languages, and letters missing from the display fonts.
- Start the name with `Form` only when the text appears just in the web form.
- Nothing checks the size automatically. Run `make run` and look at the changed page in both languages: the text must fit the 320 × 240 display.
- To add a letter to the fonts, run `make simulator` once to download the original font. Then, in `src/ui/fonts`, run `npx lv_font_conv` with the options in the header of each `accents_*.c` file, adding the letter to `--symbols` in both.

The project supports two languages today. A third one also changes the language selection, the saved setting, and the web form, so open a feature request before starting.

## Test on a board

Include the exact board model and revision, the display and touch controllers, and what you checked: display, colors, touch, microSD, Wi-Fi, web form, and API polling. A successful build alone does not confirm hardware support.

## Releases

Versions follow [Semantic Versioning](https://semver.org/). To prepare a release, the maintainer:

1. Sets `APP_VERSION` in `include/version.h`. The board prints it on the serial monitor at startup.
2. Moves the unreleased entries to the new version in both changelogs and updates the hardware table in both READMEs.
3. Tests the firmware on each board listed as supported.
4. Pushes a `vX.Y.Z` tag. CI builds the firmware and creates a draft GitHub Release with it and the licenses required by the [third-party notices](THIRD_PARTY_NOTICES.md). Boards offer the update only after the maintainer publishes the draft as the latest release.
5. Sets `APP_VERSION` to the next version with the `-dev` suffix.
