# IDB Remote (Web Remote for IDB Rate Display)

An ESP8266 Wi-Fi remote control for an IDB rate display board. A phone connects to the ESP's hotspot and uses an on-screen keypad. The ESP turns each key press into a serial command and sends it to the display controller.

This is the **4-digit, 3-column, 23-line** version. [Forex_remote](../Forex_remote/) is the same remote for the 5-digit, 1-column Forex board.

## How it works

```
[Phone] ── Wi-Fi ──▶ [ESP8266 web remote] ── TX, 2400 baud 8N1 ──▶ [Display controller RX]
```

1. Connect to Wi-Fi **`IDB-Web-Control`** with password **`12345678`**, then open `http://192.168.4.1`.
2. Tap **ON** to enter edit mode. The cursor starts at column 0, line 0.
3. Use **Up / Down** to change the line (0–22, wraps around) and **Left / Right** to change the column (0–2, wraps around).
4. Type the rate with **0–9**. Use **Dot** for a decimal point and **Clear** to blank the line.
5. Tap **Save / OFF** to save and leave edit mode.

**Hidden test button:** tap the page heading 5 times within 2.5 seconds to show or hide a test button, which sends `1234` to the current line. The button is labelled "TEST 12345", but this board has only 4 digits, so it sends `1234`.

## Display layout

| Setting | Value |
|---|---|
| Digits per line | 4 |
| Columns | 3, numbered 0–2 (`MAX_COLUMN_INDEX = 2`) |
| Lines per column | 23, numbered 0–22 (`MAX_LINE_INDEX_BY_COLUMN = {22, 22, 22}`) |

To change the layout, edit `MAX_COLUMN_INDEX` and `MAX_LINE_INDEX_BY_COLUMN` at the top of the sketch. Each column can have a different number of lines.

## Serial protocol (ESP → display controller)

The ESP sends 2400 baud, 8N1, on its hardware TX pin. Values are written as ASCII hex, two characters per byte.

| Packet | Format | Sent when |
|---|---|---|
| Power on | `?` | ON is tapped |
| Select line | `L` + column + line + `C0` + `M` | The cursor moves to a new line or column |
| Save / off | `L` + column + line + `30` + `M` | Save / OFF is tapped |
| Digits | `a` + [address + data] × 2 + flags + `b` | A digit, Dot or Clear is tapped |
| Menu | `M` | `/action?name=menu` (this has no button on the page) |

**Digits packet:**
- **Address:** starts at line × 2.
- **Data bytes:** `d3 d2`, then `d1 d0`, one digit per 4 bits. `d3` is the leftmost digit, and `F` means a blank digit.
- **Flags:** 4 bits, one for each digit. A `0` bit marks the decimal point position.

Example: entering `1234` on line 0 sends `a00120134` + `0F` + `b`.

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
