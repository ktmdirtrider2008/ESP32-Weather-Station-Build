<img width="558" height="328" alt="Screenshot 2026-12-28 184842" src="https://github.com/user-attachments/assets/fede57d0-2b63-4c26-9417-cb829fd46d27" />
<img width="549" height="330" alt="display1" src="https://github.com/user-attachments/assets/a98a4f60-1a6a-4dc3-b7c5-1bac7e7738c2" />

<img width="552" height="331" alt="display3" src="https://github.com/user-attachments/assets/1200d876-ebe4-4f73-becf-df77b447479c" />

# ESP32 Weather Station Build

A touchscreen weather station for the Elecrow CrowPanel Advance 7.0" (ESP32-S3, 800 x 480). It shows the time, the current conditions and a three-day forecast from Open-Meteo, plus readings from Govee Bluetooth thermometers. It also keeps a record of its own health that you can read on the screen or from a web page on your home network.

Written in the Arduino IDE, with the screens built on LVGL 8.4.

## Features

- Large clock with the day and date, the current temperature and wind, today's high and low, and sunrise and sunset
- Three-day forecast. Tap a day for its detail page: feels-like temperatures, humidity, wind and gusts, UV index, daylight, and the chance and total of rain or snow
- Temperatures colored on a 25-band scale
- Up to two Govee Bluetooth sensors, outdoor and indoor, shown in turn on the main screen
- Brightness slider with separate day and night levels, dimming automatically from 8 PM to 6 AM
- Wi-Fi setup and ZIP code entry on the touchscreen, both kept in flash
- The board's battery-backed clock chip keeps the time through a power cut (with its backup cell fitted)
- Diagnostics page: uptime, why it last restarted, Wi-Fi drops, weather errors, how often each sensor is heard, and memory, beside an event log that survives a crash
- When a weather update fails, it checks the path to the server (router, cable modem, internet) and logs where it broke
- Web page at `http://weather-xxxx.local` with the status, the event log, the serial output and pictures of every screen. It can't change any settings.

## Hardware

- Elecrow CrowPanel Advance 7.0" HMI display, DIS02170A, V1.4 or V1.5 (ESP32-S3-WROOM-1-N16R8: 16 MB flash, 8 MB PSRAM, GT911 touch)
- Optional: Govee Bluetooth thermometers - H5074, H5072, H5075, H5100-H5108, H5174 or H5177

## Software

Use these versions. The touch controller needs core 3.0.2 and LovyanGFX 1.1.16, and the station is built and tested with lvgl 8.4.0 and the `lv_conf.h` in this repository.

| Item | Version |
|---|---|
| esp32 boards package (Espressif) | **3.0.2** |
| LovyanGFX | **1.1.16** |
| lvgl | **8.4.0** |
| ArduinoJson | 7.x |

Arduino IDE board settings:

- Board: ESP32S3 Dev Module
- Flash Size: 16MB
- PSRAM: OPI PSRAM
- Partition Scheme: Huge APP
- USB CDC On Boot: Disabled

## Setup

1. Install the boards package and the three libraries at the versions above.
2. Copy `lv_conf.h` from this repository into your Arduino `libraries` folder, next to the `lvgl` folder (not inside it). That's the `libraries` folder inside your sketchbook folder, which the Arduino IDE shows under File > Preferences > Sketchbook location. This is the configuration the station is built and tested with: it turns on the fonts the sketch uses, puts a 512 KB memory pool in PSRAM, takes LVGL's clock from `millis()` and selects LVGL's dark theme. If an `lv_conf.h` is already there for another project, keep a copy of that one first.
3. Open `advance7_lvgl/advance7_lvgl.ino`. The other files in that folder open with it.
4. Optionally, look through the USER CONFIG block near the top of the sketch: units (`IMPERIAL`), the default location, the Govee sensor addresses and the auto-dim hours.
5. Upload.
6. On the board, tap the gear at the top right for Settings. Tap the gear on the Wi-Fi card to choose your network and enter its password, then tap the Location card to enter your ZIP code. Both are kept in flash.

### Govee sensors

With `GOVEE_MAC` left empty, the board uses the first Govee sensor it hears, which is fine with just one nearby. To pin a particular sensor, put its Bluetooth address in `GOVEE_MAC`; a phone Bluetooth scanner app will show it.

A second, indoor sensor goes in `GOVEE_MAC_IN`. While `GOVEE_MAC` is set and `GOVEE_MAC_IN` is empty, the board lists the other Govee sensors it hears for its first few minutes after power-on. The serial monitor shows each one and the line to paste in; the Settings page shows the strongest.

## Using it

- On the main screen, tap a forecast day for its detail page, or the gear for Settings.
- Settings holds the Wi-Fi, location, brightness and auto-dim controls, and buttons for the Info and Diagnostics pages.
- The BOOT button also jumps to Settings and back, for when a case covers the screen.
- Any page other than the main screen goes back to it after 5 minutes without a touch.
- The web page's address is on the Diagnostics page.

## Data sources

- Weather: [Open-Meteo](https://open-meteo.com), no API key needed
- ZIP code lookup: [Zippopotam.us](https://zippopotam.us)
- Time: pool.ntp.org and time.nist.gov
- The path check after a failed update tries your router, the cable modem's page at 192.168.100.1 and 1.1.1.1. Change or blank these in USER CONFIG.

## Files

| File | What it is |
|---|---|
| `advance7_lvgl/advance7_lvgl.ino` | The sketch. Its header lists every revision. |
| `advance7_lvgl/lgfx_conf.h` | Display and touch configuration for the CrowPanel (LovyanGFX) |
| `advance7_lvgl/font_clock_180.c` | Clock digits, Montserrat Medium 180 px |
| `advance7_lvgl/font_temp_100.c` | Temperature digits, Montserrat Medium 100 px |
| `advance7_lvgl/font_day_44.c` | Day name, Montserrat Medium 44 px |
| `lv_conf.h` | LVGL settings: the fonts, memory pool, clock and theme the sketch needs. Goes in your Arduino `libraries` folder. |

## License

MIT - see [LICENSE](LICENSE). The three font files are generated from Montserrat, which is under the SIL Open Font License 1.1. LVGL, LovyanGFX, ArduinoJson and the ESP32 core keep their own licenses.
