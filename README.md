# AI Usage Visualizer

[![English](https://img.shields.io/badge/lang-en-blue)](README.md)
[![Português](https://img.shields.io/badge/lang-pt--BR-green)](docs/pt-BR/README.md)
[![CI](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml/badge.svg)](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-yellow)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)](platformio.ini)
[![LVGL 8.3](https://img.shields.io/badge/LVGL-8.3-blue)](https://github.com/lvgl/lvgl/tree/v8.3.11)

An open-source ESP32 touchscreen dashboard for monitoring Claude Code and OpenAI Codex usage in real time, powered by LVGL with a native simulator for macOS and Linux.

It keeps the 5-hour and weekly usage of both tools visible on a small display, away from your editor and terminal.

![ESP32-2432S028R board showing Claude Code and OpenAI Codex usage](docs/images/board.jpg)

*The dashboard on an ESP32-2432S028R, with sample values.*

![Dashboard with simulated Claude Code and OpenAI Codex usage](docs/images/dashboard-en.png)

*Rendered from the project's UI code with simulated data. This is not a photo of a board.*

> [!IMPORTANT]
> The board reads usage from an HTTP API on your network. Use the [included one](#usage-api), which runs in the background on macOS, Linux, or Windows, or write your own from the [API contract](#api-contract).

## Status

| Area | State |
| --- | --- |
| Dashboard, demo scenarios, and simulator for macOS and Linux | Implemented |
| Wi-Fi setup by hotspot, USB, or microSD, web settings form, API polling | Implemented. USB and the web form were checked on one board |
| Usage API for macOS, Linux, and Windows | Implemented. Used on Ubuntu 26.04. On macOS, only the automated tests run, in CI. The Windows version has not been tried on a real computer yet |
| English and Brazilian Portuguese interface | Implemented |
| Settings pages with brightness, rotation, and board details | Implemented. Used on one board |
| Updates over Wi-Fi | Implemented. The check, a complete update, and the return to the previous version were tested on one board |
| Prebuilt firmware in GitHub Releases | From version 0.1.0, for the board below |

## Hardware

| Board | Display and touch | State |
| --- | --- | --- |
| ESP32-2432S028R (Cheap Yellow Display) | ILI9341 320 × 240, XPT2046 | Firmware starts and connects to Wi-Fi. Colors checked on one board. A check of the four touch corners is pending. |

Boards sold under this name come in different revisions. Check yours before flashing. For another revision, adjust the display controller and pins in `platformio.ini`. `src/platform/cyd.cpp` sets the orientation, color order, inversion, and gamma for a natively landscape panel. If the image is upside down, use **Rotate** in the settings.

| Device | GPIO pins |
| --- | --- |
| TFT on HSPI | SCLK 14, MOSI 13, MISO 12, CS 15, DC 2, backlight 21 |
| microSD on VSPI, during startup | SCLK 18, MOSI 23, MISO 19, CS 5 |
| XPT2046 on VSPI | SCLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 |

On a first run, check the backlight, orientation, colors, and the four touch corners. The touch limits in `readTouch`, in the same file, were measured on one board.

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
| `make wifi` | Sends the Wi-Fi name and password over USB, from `.env` if it exists |
| `make monitor` | Opens the serial monitor at 115200 baud |
| `make api` | Installs the usage API and starts it in the background |
| `make api-remove` | Stops the usage API and deletes its key and data |
| `make test` | Tests the tools and the translations |

With more than one serial port, name the one to use. On Linux, it is usually `/dev/ttyUSB0`:

```bash
make upload PLATFORMIO_UPLOAD_PORT=/dev/cu.usbserial-XXXX
make wifi PORT=/dev/cu.usbserial-XXXX
make monitor PLATFORMIO_MONITOR_PORT=/dev/cu.usbserial-XXXX
```

Close the serial monitor before flashing or running `make wifi`. The TFT_eSPI warning about `TOUCH_CS` is expected because the touch controller has its own driver.

The simulator shows **SIMULATED** and cycles through three local scenarios with the refresh button. The settings pages show example network details. It does not call the API.

## Usage API

`make api` starts a small server that also starts when you log in, using systemd on Linux, launchd on macOS, and Task Scheduler on Windows. It needs only Python 3.9 or later and [Codex](https://developers.openai.com/codex) signed in. It never reads your account tokens.

1. Run `make api`. It prints the URL and key for the [board's web form](#api). Run it again after moving this folder or updating Node.js.
2. Let Claude Code send its usage limits to the API. Add the `statusLine` block it printed inside the outer braces of `~/.claude/settings.json`, or to `settings.json` in `CLAUDE_CONFIG_DIR` if you set it. The command prints nothing by itself, so to keep your current status line, add its command after `statusline`, as in this example:

   ```json
   "statusLine": {
     "type": "command",
     "command": "python3 /path/to/ai-usage-visualizer/tools/usage_api.py statusline ~/.claude/statusline.sh"
   }
   ```

3. Send a message in Claude Code. Until the first reading, the API answers with HTTP 503 and the board shows **Offline**.
4. Allow TCP port 8765 on your local network if a firewall is on. With ufw, use your own network range: `sudo ufw allow from 192.168.1.0/24 to any port 8765 proto tcp`. On macOS, allow Python if the system asks. For Windows, see [below](#windows).

| Tool | Source | Refresh |
| --- | --- | --- |
| Claude Code | [Status line data](https://code.claude.com/docs/en/statusline), sent only to Claude.ai subscribers | While you use Claude Code on this computer |
| Codex | `codex app-server` | When the board or the browser page asks, at most every 5 minutes |

### Windows

Only the usage API supports Windows. It needs neither Make nor `make setup`. In PowerShell, inside the project folder, use these commands in place of `make api` and `make api-remove`:

```powershell
python tools/usage_api.py install
python tools/usage_api.py remove
```

- The `statusLine` block works with Git Bash and PowerShell. If your current status line is a Bash script, put `bash` before it: `statusline bash ~/.claude/statusline.sh`.
- To let the board reach the API, set your network as private and run this in PowerShell as administrator:

  ```powershell
  New-NetFirewallRule -DisplayName "AI Usage Visualizer" -Direction Inbound -Protocol TCP -LocalPort 8765 -RemoteAddress LocalSubnet -Profile Private -Action Allow
  ```

  If Windows asked about Python before and you refused, also delete the block rules it created for Python, because they take priority.

### Browser page

While the API runs, open `http://localhost:8765` on the same computer. The page shows the usage of both tools, when each window resets, and the time of each reading, in English or Portuguese. It refreshes every 30 seconds while the tab is visible.

![Browser page with the usage of Claude Code and OpenAI Codex](docs/images/browser-en.png)

*The browser page, with sample values.*

It needs no key because it opens only on the computer that runs the API. Other devices on the network get HTTP 401.

### Readings

A window that has reset, or that the tool does not report, shows 0% on the board. The time on the display is that of the older of the two readings. Reserve a fixed address for the computer in your router, because the board stores the URL.

## Configure the board

### Wi-Fi

Use a 2.4 GHz network. The name can have up to 32 bytes, and the password 8 to 64 bytes. Leave the password empty for an open network.

- **Hotspot.** Without a saved network, or after about 30 seconds without connecting, the board creates its own. Join it with the name and password on the display, open `http://192.168.4.1`, and enter your Wi-Fi. The **Hotspot** page in the settings also turns it on and off.
- **USB.** Copy `.env.example` to `.env`, fill it in, and run `make wifi`. Without `.env`, the command asks for the details. Git ignores `.env`, and the firmware does not include it.
- **microSD.** On a FAT32 card, create `wifi.txt` in UTF-8 without BOM, with the network name on the first line and the password on the second. Insert the card with the board off, then turn it on. The board reads the file only when no Wi-Fi is saved. Delete the file afterward because it holds the password in plain text.

### API

1. After connecting, the board shows an address, the user `admin`, and a password that changes at every restart. Tap **Settings** to see them again. The hotspot uses the same password.
2. Open the address on a device in the same network.
3. Enter the full API URL and key, then select **Save and refresh**. To keep the saved key, leave it blank while the URL stays the same.

The form uses HTTP with Basic authentication, so the key crosses your network in plain text. Use it only on a trusted network. The board stores the Wi-Fi details, URL, and key unencrypted in its flash. See the [security policy](SECURITY.md).

### Settings

**Settings** opens the first page, and the middle button goes to the next one. The number under the title shows where you are, such as **Page 1/5**.

| Page | Content |
| --- | --- |
| Network | Address, user, and password of the web form, API key state, and connection status |
| Update | Installed and latest versions, and the button that checks and installs |
| Screen | Brightness and time until the screen turns off, which is never by default |
| Options | Rotate the screen, light it when any usage reaches 85%, and language |
| Board | Version, uptime, free memory, author, repository, and restart |
| Hotspot | The board's own Wi-Fi: switch, name, password, and address |

The board saves these choices, except the hotspot switch. Restart and install need a second tap.

### Update over Wi-Fi

On the **Update** page, tap **Check**. If there is a newer [release](https://github.com/euMts/ai-usage-visualizer/releases), tap **Install** and then **Confirm**. The board never updates by itself.

It looks for a new version one minute after starting and every 12 hours, or an hour after a failure. When there is one, the home screen shows **New version** beside **Settings**, which opens this page. The check only requests the public page of the latest release and sends no usage data.

The download goes to a spare area of the flash, so a failure keeps the current version. After restarting, leave the board on for 30 seconds: if the new version crashes or loses power before that, the board goes back to the previous one.

A board flashed before this feature needs one `make upload` by USB, because the update uses a new flash layout.

### Language

Tap **EN** or **PT** on the **Options** page of the settings, or choose a language in the web form. The board saves the choice and starts in English by default.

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
| `tools/` | Usage API, its browser page, and tests, Wi-Fi setup script, and Python requirements |

The code uses C++, the Arduino framework for ESP32, LVGL, TFT_eSPI, and XPT2046_Touchscreen. Versions are pinned in `platformio.ini`, `CMakeLists.txt`, and `tools/requirements.txt`.

## Contributing

Read the [contributing guide](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md). Reports from physical boards are especially useful. Changes are listed in the [changelog](CHANGELOG.md).

## Support the project

You can support development on [Buy Me a Coffee](https://www.buymeacoffee.com/euMts).

## License

The code is available under the [MIT License](LICENSE). Dependencies and fonts keep their own licenses, listed in the [third-party notices](THIRD_PARTY_NOTICES.md).

This is an independent project, not affiliated with or endorsed by Anthropic or OpenAI. Claude and Codex are names of their respective owners.
