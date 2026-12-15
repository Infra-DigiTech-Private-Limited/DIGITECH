# P10 GPS Clock / Timer (ESP32-S3, 3 × 2 panels)

A clock and timer on six P10 HUB12 LED panels, arranged 3 wide × 2 high (96 × 32 pixels), driven by an ESP32-S3. The **top row** shows the time. The **bottom row** can show a countdown, count-up, date, scrolling text or days left. Everything is set up from a phone through a built-in Wi-Fi web page.

Firmware version: `3.5.1-brightness-fix`

## Folder contents

| Path | Purpose |
|---|---|
| `Clock_working.ino` | Main firmware |
| `DMD32.h` / `DMD32.cpp` | **Modified** DMD32 panel driver (double-buffered, no flicker). Use this copy, not the library from the Library Manager. |
| `fonts/` | Font files for the panel driver |
| `data/settings.html` | Settings page (served at `/`) |
| `data/control.html` | Timer control page (served at `/control`) |
| `partitions.csv` | Custom partition table for ESP32-S3 N16R8 (16 MB flash) |

## Time sources

The clock picks the best available source, in this order:

1. **GPS** (UTC)
2. **NTP** internet time, when the clock is connected to a Wi-Fi network
3. **DS1307 RTC**, which keeps time through power cuts and is corrected automatically from GPS or NTP
4. The firmware's compile time, as a last fallback

The time zone is a fixed UTC offset (India by default). Daylight-saving changes are not applied automatically.

## Display

**Top row (panels 1–3):** the clock, in 12-hour (AM/PM) or 24-hour format, with an optional blinking colon.

**Bottom row (panels 4–6):** choose one of these modes:

| Mode | Shows |
|---|---|
| Off | Blank |
| Countdown | Countdown timer (up to 99:59:59) |
| Count-up | Stopwatch |
| Timer (both) | Countdown or count-up, chosen from the control page |
| Date | Weekday, month name and year |
| Scroll | Scrolling custom text (up to 127 characters) |
| Days left | A "DAYS LEFT" number (0–9999) that you enter on the control page. It does not count down on its own. |

**Font styles** (for each row): Classic 5×7, Bold 5×7, Digital seven-segment (numbers only), Shadow, or Big wide. All styles are at most 13 pixels high.

**Buzzer:** sounds three short beeps when a countdown reaches zero. You can turn this off in Settings.

## Wiring (ESP32-S3)

**P10 HUB12 panels** (the pins are set in `DMD32.h`):

| Panel signal | GPIO |
|---|---|
| nOE | 15 |
| A | 16 |
| B | 17 |
| CLK | 18 |
| SCLK (latch) | 21 |
| R (data) | 14 |

**Other connections** (the pins are set in `Clock_working.ino`):

| Device | GPIO |
|---|---|
| GPS module TX → ESP RX | 4 (9600 baud) |
| DS1307 SDA / SCL | 8 / 9 |
| Active buzzer | 11 |
| Status LED (off by default) | 48 |

## Wi-Fi and web pages

| Setting | Value |
|---|---|
| Hotspot name | `Digitechclock` |
| Password | `clock123` |
| Settings page | `http://192.168.4.1/` or `http://Digitechclock.local/` |
| Timer control page | `http://192.168.4.1/control` |

The hotspot always stays on. You can also connect the clock to a Wi-Fi network from the Settings page (with scanning) so that it gets NTP time. Settings has an optional **admin PIN**. When the PIN is set, every change to the clock requires it.

The pages talk to the firmware over a WebSocket at `/ws`, with HTTP polling as a fallback. The firmware also has these API endpoints: `/api/status`, `/api/settings`, `/api/timer`, `/api/wifi/scan`, `/api/identify` (panel test pattern) and `/api/reboot`.

## Uploading

1. Install the libraries below.
2. In Arduino IDE, select an **ESP32-S3** board with 16 MB flash and 8 MB PSRAM (N16R8). Set **Partition Scheme** to **Custom**, so the IDE uses `partitions.csv` from the sketch folder.
3. Upload `Clock_working.ino`.
4. Upload the `data/` folder to LittleFS with the **LittleFS upload** plugin. If you skip this step, the web pages will not load.

Do not use GPIO 35–37 for anything. On N16R8 modules, the octal PSRAM uses those pins.

## Libraries

- [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus)
- [RTClib](https://github.com/adafruit/RTClib) by Adafruit
- [ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer) and [AsyncTCP](https://github.com/ESP32Async/AsyncTCP)
- [ArduinoJson](https://arduinojson.org/) 6.x or 7.x
- DMD32: **use the modified copy in this folder**. The upstream library does not have `swapBuffers()`, so the sketch will not compile with it.
- WiFi, LittleFS, Preferences, ESPmDNS and DNSServer (included with the ESP32 board package)
