# Call Bell System (NCS Sev)

An ESP32 RF-to-serial controller for a call bell system with up to 100 calling units. Each calling unit is a 3-button 433 MHz RF remote (EV1527). When a button is pressed, the controller sends a coded serial frame to the connected display or annunciator. Calling units are set up from a phone through a built-in Wi-Fi web page.

Unlike [Call_Bell_System_Industrial](../Call_Bell_System_Industrial/), this version has **no LEDs, buzzer or call queue** on the controller. It only receives RF and sends serial codes. The connected display shows and manages the calls.

## Folder contents

| Path | Purpose |
|---|---|
| `sketch_aug21a/sketch_aug21a.ino` | Controller firmware |
| `sketch_aug21a/data/` | Setup web page (`index.html`, `logo.png`) served from LittleFS |
| `data/` | Copy of the same web page files |

## How it works

```
[Calling Unit 1  ] ─┐
[Calling Unit 2  ] ─┼── 433 MHz RF (EV1527) ──▶ [ESP32] ── Serial TX, 2400 baud ──▶ [Display / annunciator]
[Calling Unit 100] ─┘                              │
                                              Wi-Fi hotspot ──▶ phone (setup page)
```

Each calling unit has three buttons:

| Button | Function |
|---|---|
| Button 1 | Call |
| Button 2 | Emergency |
| Button 3 | Reset |

Each button press sends one 6-byte frame, written as text in hex inside brackets (for example `(AA5555AAA555)`). The frame is sent **3 times**, 20 ms apart, on the ESP32's main serial port (`Serial` TX) at **2400 baud**. Holding a button down does not repeat the frame.

## Serial code format

Calling unit *n* uses **SERIES *n*** (unit 1 → SERIES 001, unit 2 → SERIES 002, and so on). The frame has these bytes:

| Bytes | Meaning |
|---|---|
| 1–4 | Series number (unit ID), built from the 256-series code table |
| 5–6 | Button: `A5 55` = Call, `5A 55` = Emergency, `55 5A` = Reset |

Examples:

| Unit | Call | Emergency | Reset |
|---|---|---|---|
| 1 | `(AA5555AAA555)` | `(AA5555AA5A55)` | `(AA5555AA555A)` |
| 2 | `(AA555AAAA555)` | `(AA555AAA5A55)` | `(AA555AAA555A)` |
| 100 | `(5A55AAA5A555)` | `(5A55AAA55A55)` | `(5A55AAA5555A)` |

## Pins

| GPIO | Use |
|---|---|
| 2 | RF receiver data (433 MHz) |
| TX0 (`Serial`) | Serial code output to the display, 2400 baud |

## Setup (web page)

1. Power on the controller.
2. On a phone, connect to Wi-Fi **`DT-NCS02`** with password **`DIGITECH`**.
3. The setup page should open by itself. If it doesn't, open `http://192.168.4.1` or `http://digitechncssystem.local`.
4. Tap **Add Calling Unit**, then press Button 1, Button 2 and Button 3 on the calling unit, one at a time, when prompted.

The page also lets you **Replace** a unit, **Remove** a unit, or **Remove All Units**. Units are numbered in the order you register them, and that number decides the unit's series code.

Paired units are stored in flash as one compact table, so they survive a power cut. If the controller was previously running the older per-key storage format, the firmware converts the saved units to the compact table the first time it starts.

## Uploading

1. Install the libraries below.
2. In Arduino IDE, open `sketch_aug21a/sketch_aug21a.ino`, select your ESP32 board, and choose a partition scheme that includes LittleFS (SPIFFS).
3. Upload the sketch.
4. Upload the `sketch_aug21a/data/` folder to LittleFS with the **LittleFS upload** plugin. If you skip this step, the setup page will not load.

## Libraries

- [rc-switch](https://github.com/sui77/rc-switch): RF decoding
- [ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer) and [AsyncTCP](https://github.com/ESP32Async/AsyncTCP)
- WiFi, LittleFS, Preferences, ESPmDNS and DNSServer (included with the ESP32 board package)

## Settings in the sketch

| Constant | Default | Meaning |
|---|---|---|
| `REMOTES_TO_PAIR` | 100 | Number of calling units (maximum 100) |
| `AP_NAME` / `AP_PASSWORD` | `DT-NCS02` / `DIGITECH` | Wi-Fi hotspot name and password |
| `LOCAL_HOSTNAME` | `digitechncssystem` | Address for `http://<name>.local` |
| `SERIAL_OUTPUT_BAUD` | 2400 | Serial speed to the display |
| `SERIAL_REPEAT_COUNT` / `SERIAL_REPEAT_GAP_MS` | 3 / 20 | How many times each frame is sent, and the gap between sends |
| `RF_DEBUG_LOG` | `false` | Set to `true` to print received RF codes |

## Note

Start-up messages (such as `Call Bell System ready` and the Wi-Fi details) and any debug output go out on the same serial line as the call codes. The display should ignore any line that is not a bracketed frame.
