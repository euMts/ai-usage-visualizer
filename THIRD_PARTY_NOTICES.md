# Third-party notices

The [MIT License](LICENSE) covers the original code in this repository. The components below keep their own licenses and copyright notices.

## Included in this repository

| Files | Source | License |
| --- | --- | --- |
| `src/ui/fonts/accents_16.c`, `src/ui/fonts/accents_18.c` | Accented glyphs converted from Montserrat Medium, Copyright 2011 The Montserrat Project Authors | [SIL OFL 1.1](src/ui/fonts/OFL.txt) |
| `CODE_OF_CONDUCT.md` and its translation | Contributor Covenant 2.1 | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |

## Downloaded at build time

| Component | Used by | License |
| --- | --- | --- |
| [LVGL 8.3.11](https://github.com/lvgl/lvgl/blob/v8.3.11/LICENCE.txt), Copyright 2021 LVGL Kft | Firmware, simulator | MIT |
| Montserrat Medium, bundled with LVGL | Firmware, simulator | SIL OFL 1.1 |
| [Font Awesome 5 Free](https://github.com/FortAwesome/Font-Awesome/blob/5.x/LICENSE.txt) symbols, bundled with LVGL | Firmware | SIL OFL 1.1 (fonts) |
| [DejaVu Sans](https://dejavu-fonts.github.io/License.html), bundled with LVGL | Simulator on Linux | Bitstream Vera and Arev font licenses |
| [stb_truetype](https://github.com/nothings/stb/blob/master/LICENSE), Copyright 2017 Sean Barrett | Simulator on Linux | MIT or public domain |
| [TFT_eSPI 2.5.43](https://github.com/Bodmer/TFT_eSPI/blob/master/license.txt), Copyright 2023 Bodmer, with parts Copyright 2012 Adafruit Industries | Firmware | FreeBSD, BSD, and MIT |
| [XPT2046_Touchscreen](https://github.com/PaulStoffregen/XPT2046_Touchscreen), Copyright 2015 Paul Stoffregen | Firmware | MIT |
| [Arduino core for the ESP32](https://github.com/espressif/arduino-esp32/blob/master/LICENSE.md) 2.0.17 | Firmware | LGPL 2.1 |
| [ESP-IDF](https://github.com/espressif/esp-idf/blob/master/LICENSE), bundled with the Arduino core | Firmware | Apache 2.0, with third-party components |
| [SDL2](https://github.com/libsdl-org/SDL/blob/SDL2/LICENSE.txt) or [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) | Simulator | Zlib |

## Distributing binaries

Compiled firmware statically links the components above. Publish it with these notices, the full license texts, and the exact source revision, so recipients can rebuild it with a modified LGPL library. A distributed simulator bundle must also include the Montserrat license and, on Linux, the DejaVu license.
