# Call Bell System (Industrial)

A wireless call bell controller built on an ESP32-S3. Each work position has a 3-button 433 MHz RF **calling unit** (EV1527 remote). The **controller** lights one LED per calling unit, sounds a buzzer, and keeps active calls in a queue. Setup is done from a phone through a built-in Wi-Fi web page, with no app needed.

## Folder contents

| File | Purpose |
|---|---|
| `Call_Bell_System_Industrial.ino` | Controller firmware |
| `data/index.html` | Setup web page (served from LittleFS) |
| `data/logo.png` | Logo shown on the web page |

## How it works

```
[Calling Unit 1] ─┐
[Calling Unit 2] ─┼── 433 MHz RF (EV1527) ──▶ [ESP32-S3 controller: LEDs + buzzer + reset button]
[Calling Unit n] ─┘                                     │
                                                  Wi-Fi hotspot ──▶ phone (setup page)
```

Each calling unit has three buttons:

| Button | Action | Controller response |
|---|---|---|
| Button 1 | **Call** | The unit's LED turns on steadily, there is a short beep, and the call joins the queue |
| Button 2 | **Alert** (works only after Button 1) | The unit's LED blinks and the buzzer sounds on and off until the call is cleared |
| Button 3 | **Reset** | Clears that unit's call |

**Common reset button:** each press clears the **oldest** active call in the queue, one call per press.

Calls, queue order, and paired units are saved in flash memory, so they survive a power cut.

## Pins

| GPIO | Use |
|---|---|
| 2 | RF receiver data (433 MHz) |
| 9 | Buzzer (active HIGH) |
| 17 | Common reset button to GND (internal pull-up) |
| 18 | Power LED |
| 4, 5, 6, 7, 15, 16, 8, 10, 11, 12, 13, 14 | Call LEDs for calling units 1–12, in this order |

The firmware is set for **9** calling units. To change this, edit `REMOTES_TO_PAIR` at the top of the sketch (the maximum is 12). Calling units are numbered in the order you register them, and unit 1 uses the LED on GPIO 4.

## Setup (web page)

1. Power on the controller.
2. On a phone, connect to Wi-Fi **`Digitech-Call-Bell-System`** with password **`DIGITECH`**.
3. The setup page should open by itself. If it doesn't, open `http://192.168.4.1` or `http://digitechcallsystem.local`.
4. Tap **Add Calling Unit**, then press Button 1, Button 2 and Button 3 on the calling unit, one at a time, when prompted.

From the same page you can **Replace** a unit (the old unit stays active until the new one is fully registered), **Remove** a unit, or **Remove All Units**. The page also shows each unit's live status: Ready, Call Active or Alert Active.

## Uploading

1. Install the libraries below.
2. In Arduino IDE, select your ESP32-S3 board and a partition scheme that includes LittleFS (SPIFFS).
3. Upload `Call_Bell_System_Industrial.ino`.
4. Upload the `data/` folder to LittleFS with the **LittleFS upload** plugin. If you skip this step, the setup page will not load.

## Libraries

- [rc-switch](https://github.com/sui77/rc-switch): RF decoding
- [ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer) and [AsyncTCP](https://github.com/ESP32Async/AsyncTCP)
- WiFi, LittleFS, Preferences, ESPmDNS and DNSServer (included with the ESP32 board package)

## Settings in the sketch

| Constant | Default | Meaning |
|---|---|---|
| `REMOTES_TO_PAIR` | 9 | Number of calling units |
| `AP_NAME` / `AP_PASSWORD` | `Digitech-Call-Bell-System` / `DIGITECH` | Wi-Fi hotspot name and password |
| `LOCAL_HOSTNAME` | `digitechcallsystem` | Address for `http://<name>.local` |
| `LED_BLINK_INTERVAL_MS` | 350 | LED blink speed during an alert |
| `ALERT_BUZZER_ON_MS` / `ALERT_BUZZER_OFF_MS` | 450 / 550 | Buzzer pattern during an alert |
| `RF_DEBUG_LOG` | `false` | Set to `true` to print received RF codes on the Serial Monitor (115200 baud) |
