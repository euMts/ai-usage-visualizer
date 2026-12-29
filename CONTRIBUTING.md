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

Interface text lives in `src/i18n/text.h`, and each entry needs both languages to compile. Translated documents live in `docs/pt-BR/`. Write code comments and commit messages in English.

## Test on a board

Include the exact board model and revision, the display and touch controllers, and what you checked: display, colors, touch, microSD, Wi-Fi, web form, and API polling. A successful build alone does not confirm hardware support.

## Releases

Versions follow [Semantic Versioning](https://semver.org/). To prepare a release, the maintainer:

1. Sets `APP_VERSION` in `include/version.h`. The board prints it on the serial monitor at startup.
2. Moves the unreleased entries to the new version in both changelogs and updates the hardware table in both READMEs.
3. Tests the firmware on each board listed as supported.
4. Creates a `vX.Y.Z` tag and a GitHub Release. Attached firmware names the board and version and follows the [third-party notices](THIRD_PARTY_NOTICES.md).
5. Sets `APP_VERSION` to the next version with the `-dev` suffix.
