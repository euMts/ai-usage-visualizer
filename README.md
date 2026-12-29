# AI Usage Visualizer

[![English](https://img.shields.io/badge/lang-en-blue)](README.md)
[![Português](https://img.shields.io/badge/lang-pt--BR-green)](docs/pt-BR/README.md)
[![CI](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml/badge.svg)](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-yellow)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)](platformio.ini)
[![LVGL 8.3](https://img.shields.io/badge/LVGL-8.3-blue)](https://github.com/lvgl/lvgl/tree/v8.3.11)

An open-source ESP32 touchscreen dashboard for monitoring Claude Code and OpenAI Codex usage in real time, powered by LVGL with a native simulator for macOS and Linux.

It keeps the 5-hour and weekly usage of both tools visible on a small display, away from your editor and terminal.

![Dashboard with simulated Claude Code and OpenAI Codex usage](docs/images/dashboard-en.png)

*Rendered from the project's UI code with simulated data. This is not a photo of a board.*

> [!IMPORTANT]
> The board reads usage from an HTTP API that you provide. This repository does not include that API or connect to Claude or OpenAI accounts. See the [API contract](#api-contract).

## Status

| Area | State |
| --- | --- |
| Dashboard, demo scenarios, and simulator for macOS and Linux | Implemented |
| Wi-Fi setup by microSD or USB, web settings form, API polling | Implemented, pending validation on a physical board |
| English and Brazilian Portuguese interface | Implemented |
| Touch calibration and display checks on the board | Planned |
| Prebuilt firmware in GitHub Releases | Planned, after hardware validation |

## Hardware

| Board | Display and touch | State |
| --- | --- | --- |
| ESP32-2432S028R (Cheap Yellow Display) | ILI9341 320 × 240, XPT2046 | Firmware builds. Physical validation is pending. |

Boards sold under this name come in different revisions. Check yours before flashing. For another revision, adjust the display controller and pins in `platformio.ini`.

| Device | GPIO pins |
| --- | --- |
| TFT on HSPI | SCLK 14, MOSI 13, MISO 12, CS 15, DC 2, backlight 21 |
| microSD on VSPI, during startup | SCLK 18, MOSI 23, MISO 19, CS 5 |
| XPT2046 on VSPI | SCLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 |

On a first run, check the backlight, orientation, colors, and the four touch corners. The touch limits in `readTouch`, in `src/platform/cyd.cpp`, are provisional.

## Install

You need Git, Make, a C++ compiler, and Python 3 with pip. The simulator also needs SDL2 2.32 or a later 2.x release.

On macOS:

```bash
xcode-select --install   # if the tools are missing
brew install sdl2
```

On Ubuntu 26.04:

```bash
sudo apt install git build-essential python3-pip libsdl2-dev
sudo usermod -aG dialout "$USER"   # access to the board over USB
```

Log out and back in for the `dialout` group to take effect. Ubuntu 24.04 packages an SDL2 older than the simulator needs, but it can build the firmware.

Then, on either system:

```bash
git clone https://github.com/euMts/ai-usage-visualizer.git
cd ai-usage-visualizer
make setup
```

`make setup` installs CMake and PlatformIO in `.tools/`. The first builds download the pinned libraries.

## Commands

| Command | Result |
| --- | --- |
| `make run` | Builds and opens the simulator at the largest 4:3 size that fits |
| `make run SCALE=1` | Opens it at 320 × 240. Accepts 1 to 5 |
| `make simulator` | Builds `build/visualizer.app` on macOS or `build/visualizer` on Linux |
| `make firmware` | Builds `.pio/build/cyd/firmware.bin` |
| `make upload` | Builds and flashes the board over USB |
| `make wifi` | Sends the Wi-Fi name and password over USB |
| `make monitor` | Opens the serial monitor at 115200 baud |

With more than one serial port, name the one to use. On Linux, it is usually `/dev/ttyUSB0`:

```bash
make upload PLATFORMIO_UPLOAD_PORT=/dev/cu.usbserial-XXXX
make wifi PORT=/dev/cu.usbserial-XXXX
make monitor PLATFORMIO_MONITOR_PORT=/dev/cu.usbserial-XXXX
```

Close the serial monitor before flashing or running `make wifi`. The TFT_eSPI warning about `TOUCH_CS` is expected because the touch controller has its own driver.

The simulator shows **SIMULATED** and cycles through three local scenarios with **Next**. It does not call the API.

## Configure the board

### Wi-Fi

Use a 2.4 GHz network. The name can have up to 32 bytes, and the password 8 to 64 bytes. Leave the password empty for an open network.

- **USB.** Run `make wifi` and enter the details. Use it again to change networks.
- **microSD.** On a FAT32 card, create `wifi.txt` in UTF-8 without BOM, with the network name on the first line and the password on the second. Insert the card with the board off, then turn it on. The board reads the file only when no Wi-Fi is saved. Delete the file afterward because it holds the password in plain text.

### API

1. After connecting, the board shows an address, the user `admin`, and a password that changes at every restart. Tap **Settings** to see them again.
2. Open the address on a device in the same network.
3. Enter the full API URL and key, then select **Save and refresh**. To keep the saved key, leave it blank while the URL stays the same.

The form uses HTTP with Basic authentication, so the key crosses your network in plain text. Use it only on a trusted network. The board stores the Wi-Fi details, URL, and key unencrypted in its flash. See the [security policy](SECURITY.md).

### Language

Tap **EN** or **PT** at the top of the dashboard, or choose a language in the web form. On the first start, tap **Back** to reach the button. The board saves the choice and starts in English by default.

The simulator starts in Portuguese when it is the preferred system language and in English otherwise. `make wifi` follows the terminal's `LANG` variable.

## API contract

The board sends a GET request after saving, after reconnecting, and 60 seconds after each poll.

```http
GET /usage HTTP/1.1
Authorization: Bearer YOUR_KEY
Accept: application/json
```

Reply with HTTP 200 and up to 1 KiB of JSON. Usage values are whole percentages from 0 to 100. Send the time as HH:MM in the time zone you want to display.

```json
{
  "claude": {"fiveHours": 64, "weekly": 38},
  "codex": {"fiveHours": 27, "weekly": 52},
  "updatedAt": "14:32"
}
```

Use a direct URL without redirects, query parameters, or fragments. HTTPS needs a certificate from a public authority and access to `pool.ntp.org` to set the clock. For a local server, use the computer's network address, such as `http://192.168.1.10:8000/usage`.

| Display | Meaning |
| --- | --- |
| Invalid key | HTTP 401 or 403 |
| Invalid JSON | The response does not follow the contract |
| Offline | The request failed or returned another status |

The last valid reading stays on screen after an error. The bar color and label follow the usage: **Unused** at 0%, **Good** from 1%, **Warning** from 60%, **High risk** from 85%, and **Exhausted** at 100%. These ranges are project choices.

## Project structure

| Path | Purpose |
| --- | --- |
| `src/ui/` | Dashboard and fonts, shared by the board and the simulator |
| `src/i18n/` | Interface text in both languages |
| `src/services/` | Usage model, demo scenarios, and JSON validation |
| `src/platform/` | Display, touch, Wi-Fi, web form, and API requests |
| `simulator/` | Window and high-resolution drawing with SDL2, using Core Graphics and Core Text on macOS and stb on Linux |
| `include/` | LVGL settings and firmware version |
| `tools/` | Wi-Fi setup script and Python requirements |

The code uses C++, the Arduino framework for ESP32, LVGL, TFT_eSPI, and XPT2046_Touchscreen. Versions are pinned in `platformio.ini`, `CMakeLists.txt`, and `tools/requirements.txt`.

## Contributing

Read the [contributing guide](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md). Reports from physical boards are especially useful. Changes are listed in the [changelog](CHANGELOG.md).

## Support the project

You can support development on [Buy Me a Coffee](https://www.buymeacoffee.com/euMts).

## License

The code is available under the [MIT License](LICENSE). Dependencies and fonts keep their own licenses, listed in the [third-party notices](THIRD_PARTY_NOTICES.md).

This is an independent project, not affiliated with or endorsed by Anthropic or OpenAI. Claude and Codex are names of their respective owners.
