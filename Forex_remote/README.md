# Forex Remote (Web Remote for Forex Rate Display)

An ESP8266 Wi-Fi remote control for a Forex rate display board. A phone connects to the ESP's hotspot and uses an on-screen keypad. The ESP turns each key press into a serial command and sends it to the display controller.

This is the **5-digit, 1-column, 10-line** version. [IDB_Remote](../IDB_Remote/) is the same remote for the 4-digit, 3-column IDB board.

## How it works

```
[Phone] ── Wi-Fi ──▶ [ESP8266 web remote] ── TX, 2400 baud 8N1 ──▶ [Display controller RX]
```

1. Connect to Wi-Fi **`Forex-DIGITECH`** with password **`ForexIDB`**, then open `http://192.168.4.1`.
2. Tap **ON** to enter edit mode. The cursor starts at column 0, line 0.
3. Use the **arrow buttons** to choose a line. Line 9 wraps around to line 0, and line 0 wraps back to line 9.
4. Type the rate with **0–9**. Use **Dot** for a decimal point and **Clear** to blank the line.
5. Tap **Save / OFF** to save and leave edit mode.

**Hidden test button:** tap the page heading 5 times within 2.5 seconds to show or hide a **TEST 12345** button, which sends `12345` to the current line.

## Display layout

| Setting | Value |
|---|---|
| Digits per line | 5 |
| Columns | 1 (`MAX_COLUMN_INDEX = 0`) |
| Lines | 10, numbered 0–9 (`MAX_LINE_INDEX_BY_COLUMN = {9}`) |

To change the layout, edit `MAX_COLUMN_INDEX` and `MAX_LINE_INDEX_BY_COLUMN` at the top of the sketch.

## Serial protocol (ESP → display controller)

The ESP sends 2400 baud, 8N1, on its hardware TX pin. Values are written as ASCII hex, two characters per byte.

| Packet | Format | Sent when |
|---|---|---|
| Power on | `?` | ON is tapped |
| Select line | `L` + column + line + `C0` + `M` | The cursor moves to a new line or column |
| Save / off | `L` + column + line + `30` + `M` | Save / OFF is tapped |
| Digits | `a` + [address + data] × 3 + flags + `b` | A digit, Dot or Clear is tapped |
| Menu | `M` | `/action?name=menu` (this has no button on the page) |

**Digits packet:**
- **Address:** starts at line × 3.
- **Data bytes:** `d4`, then `d3 d2`, then `d1 d0`, one digit per 4 bits. `d4` is the leftmost digit, and `F` means a blank digit.
- **Flags:** 5 bits, one for each digit. A `0` bit marks the decimal point position.

Example: entering `12345` on line 0 sends `a000101230245` + `1F` + `b`.

## HTTP endpoints

| Endpoint | Purpose |
|---|---|
| `/` | Remote web page |
| `/digit?value=0…9` | Enter a digit |
| `/action?name=on\|save\|clear\|dot\|up\|down\|left\|right\|menu\|test` | Button actions |

Each endpoint replies with JSON containing `message`, `column`, `line` and `maxLine`. Everything except `on`, `menu` and `test` replies `Press ON first` until edit mode is on.

## Uploading

- Board: any ESP8266 (for example NodeMCU or ESP-01). Libraries: ESP8266WiFi and ESP8266WebServer (included with the ESP8266 board package).
- Disconnect the display controller from the ESP's TX pin while uploading, then reconnect it.

## Known issue

**Does not compile:** the first line inside `sendDigitsPacket()` is a stray `/`. Delete that line before compiling. The `IDB_Remote` sketch does not have this problem.
