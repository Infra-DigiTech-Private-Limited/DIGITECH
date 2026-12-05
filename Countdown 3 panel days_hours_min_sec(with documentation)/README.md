# Countdown Timer: 3 P10 Panels (Days : Hours : Min : Sec)

A Wi-Fi countdown timer on P10 LED panels. You set the time from a phone. An ESP8266 hosts the web page and passes commands over serial to an Arduino UNO, which drives the P10 panels. A DS3231 RTC keeps the countdown correct through power cuts. The timer counts up to 9999 days 23:59:59.

## Folders

| Folder | Board | Role |
|---|---|---|
| [COUNTDOWN_ESP](COUNTDOWN_ESP/) | ESP8266 | Wi-Fi hotspot and web page; sends commands to the UNO |
| [P10_COUNTDOWN](P10_COUNTDOWN/) | Arduino UNO | Display for **3 × 1** P10 panels (96 × 16), small font |
| [3x2panel](3x2panel/) | Arduino UNO | Display for **3 × 2** P10 panels (96 × 32), large digits |

Use the ESP sketch with **one** of the two UNO sketches, whichever matches your panel layout.

## How it works

```
[Phone] ── Wi-Fi ──▶ [ESP8266 web page] ── TX0 → RX (D0), 9600 baud ──▶ [Arduino UNO] ──▶ [P10 panels]
                                                                              │
                                                                   [DS3231 RTC] + [Buzzer]
```

1. The UNO shows **MFD BY / INFRA DIGITECH** for 3 seconds at power-up, then the timer screen (`Days  Hrs : Min : Sec`).
2. On the web page, enter days, hours, minutes and seconds, then tap **SET TIMER**.
3. Tap **START**, **STOP** (pause) or **RESET**.
4. When the countdown reaches zero, the buzzer sounds for 3 seconds.

## Serial commands (ESP8266 → UNO)

Each command is one text line at 9600 baud:

| Command | Effect |
|---|---|
| `SET,<seconds>` | Sets the countdown length, for example `SET,300` for 5 minutes |
| `START` | Starts the countdown (the finish time is saved using the RTC) |
| `PAUSE` | Pauses the countdown (the remaining time is saved) |
| `RESET` | Goes back to the last SET value |

**Power-cut behaviour:** the state is saved in EEPROM and the DS3231 keeps time while the power is off. If the timer was running when the power went off, it carries on from the correct remaining time when power returns. A paused timer stays paused.

## Wiring

**ESP8266 → UNO**

| ESP8266 | Arduino UNO |
|---|---|
| TX0 (GPIO1) | RX (D0) |
| GND | GND |

The link only goes one way (ESP → UNO), so you don't need to connect UNO TX to ESP RX.

**DS3231 RTC → UNO**

| DS3231 | Arduino UNO |
|---|---|
| VCC | 5 V |
| GND | GND |
| SDA | A4 |
| SCL | A5 |

**Buzzer:** UNO pin D2, active LOW by default. Change `BUZZER_ACTIVE_HIGH` if your buzzer is active HIGH.

**P10 panels:** standard DMD2 SPI wiring to the UNO.

## Uploading

- **ESP8266:** upload `COUNTDOWN_ESP.ino`. The ESP's TX0 pin is also its USB serial port, so the sketch prints no debug messages, because anything printed would reach the UNO as a command.
- **UNO:** **disconnect the ESP from D0 before uploading**, because the ESP's TX line interferes with uploading over USB. Reconnect it afterwards.

## Wi-Fi

| Setting | Value |
|---|---|
| Hotspot name | `DTTIMER02` |
| Password | `12345678` |
| Web page | `http://192.168.4.1` |

## Libraries

**ESP8266:** ESP8266WiFi and ESP8266WebServer (included with the ESP8266 board package)

**UNO:**
- [DMD2](https://github.com/freetronics/DMD2): P10 panels
- [RTClib](https://github.com/adafruit/RTClib) by Adafruit: DS3231
- Wire and EEPROM (built in)

## Settings in the sketches

| Constant | Default | Where | Meaning |
|---|---|---|---|
| `AP_SSID` / `AP_PASSWORD` | `DTTIMER02` / `12345678` | ESP | Wi-Fi hotspot |
| `PANELS_WIDE` / `PANELS_HIGH` | 3 / 1 or 3 / 2 | UNO | Panel layout |
| `BUZZER_PIN` | 2 | UNO | Buzzer pin |
| `BUZZER_ACTIVE_HIGH` | `false` | UNO | Buzzer polarity |
| `ALARM_DURATION_MS` | 3000 | UNO | How long the buzzer sounds at zero |
| `STARTUP_DISPLAY_MS` | 3000 | UNO | How long the start-up message shows |

## Known issues

- **Wrong Wi-Fi details on the web page:** the bottom of the web page shows `Digitechclock` / `clock123`, but the real hotspot is `DTTIMER02` / `12345678`. Update the text in `PAGE_TAIL` in `COUNTDOWN_ESP.ino`.
- **3 × 2 days limit:** the 3 × 2 display shows at most **999** days, because only 3 digits fit. Longer countdowns still run correctly, but the display shows 999 until the remaining time falls below 1000 days.
