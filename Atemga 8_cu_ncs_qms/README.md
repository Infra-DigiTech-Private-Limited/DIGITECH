# ATmega8 Calling Units: NCS and QMS

Firmware for ATmega8-based **calling units**, for both the Nurse Call System (NCS) and the Queue Management System (QMS). It also includes the **ESP8266 Wi-Fi bridges** that connect each calling unit to the central MQTT server.

```
[Calling unit keypad / buttons] → [ATmega8] ── UART 2400 baud ──▶ [ESP8266] ── Wi-Fi / MQTT ──▶ [Server 192.168.0.200:1883]
```

## Folder contents

| Path | What it is |
|---|---|
| `QMS Atmega 8 calling unit/Atmega 8 calling unit program new 0000/mtt files/` | QMS calling unit firmware: `MTT.ASM` (AVR assembler source) and `MTT.hex` |
| `QMS Atmega 8 calling unit/ESP for Atmega8 CU/wifi-keypad-transmitter-temp (Atmega8)/` | ESP8266 bridge for the QMS calling unit |
| `NCS -Atmega 8 calling unit/MTTNCS.hex` | NCS calling unit firmware (hex only, no source) |
| `NCS -Atmega 8 calling unit/MTTNCS HK PTY/new MTTNCS reverse sig/mttncs with N-E-R/mttncs-N-R-E.hex` | NCS firmware variant with reversed signals and Nurse/Emergency/Reset buttons (hex only) |
| `NCS -Atmega 8 calling unit/ncs_new_esp_updated_cu/` | **Latest** ESP8266 bridge for NCS, with repeat-message filtering |
| `NCS -Atmega 8 calling unit/nurse esp new ph 27_1_26/…/nurse_digitech/` | NCS ESP bridge, January 2026 version |
| `NCS -Atmega 8 calling unit/nurse ESP/…/nurse_digitech/` | NCS ESP bridge, older version |
| `lotus/` | "Lotus" calling unit variant: `MTT-lotus.ASM` and `mtt-lotus.hex`. It's based on the QMS `MTT.ASM`, with different token-number checking. |
| `… /atmega8 calling unit ic program settings.png` | Screenshot of the programmer settings (the same image is in the NCS and QMS folders) |

## Programming the ATmega8

The screenshot shows a **TL866** programmer using the **40-pin adapter** (parallel programming), with these fuse settings:

| Fuse | Value |
|---|---|
| Low byte | `0x61`: internal RC oscillator at 1 MHz, brown-out detection off |
| High byte | `0x59`: SPI programming enabled, **RESET pin disabled (RSTDISBL)** |
| Lock bits | `0xFF`: not locked |

> ⚠️ **High byte `0x59` disables the RESET pin.** Once a chip has this fuse set, it can **no longer be programmed over ISP/ICSP**. It must be reprogrammed on a parallel (high-voltage) programmer, such as the TL866 40-pin adapter shown in the screenshot.

## QMS ESP bridge (`wifi-keypad-transmitter-temp`)

| Setting | Value |
|---|---|
| Wi-Fi | `MANGALURU` / `DIGITECH` |
| MQTT server | `192.168.0.200:1883` |
| Client ID | `cu4` (`userName`) |
| Counter number | `4` (`number`) |

Change `userName` and `number` for each counter.

**ATmega8 → ESP** (UART 2400 baud, each message framed as `( … )`):

| Message from the calling unit | MQTT topic published | Payload |
|---|---|---|
| `(****)` | `callingUnit/cu4/nextCall/4` | `{"type":3}` |
| `(####)` | `callingUnit/cu4/repeatCall/4` | `{"type":5}` |
| `(<token number>)` | `callingUnit/cu4/randomCall/4` | `{"type":4,"token":<n>}` |

**ESP → ATmega8:**
- `(DISC       )` / `(CONT       )`: Wi-Fi or MQTT disconnected / connected
- `(P<ppp> <previous>)`: the pending token count (3 digits) and the previous token, taken from the server's JSON `{"pending", "previous"}` message on the `cu4/pending` topic

When it connects, the ESP registers itself by publishing to the `Register` topic.

## NCS ESP bridge (`ncs_new_esp_updated_cu`, latest)

| Setting | Value |
|---|---|
| Wi-Fi | `DTMAX5` / `DIGITECH` |
| MQTT server | `192.168.0.200:1883` |
| Device | `dev01`. The MQTT client ID is `dev01A` (`device` + `type`). |

Change `device` for each bed or room.

**ATmega8 → ESP** (one character at a time, UART 2400 baud):

| Character | Publishes |
|---|---|
| `N` | `call/dev01` → `nurse` |
| `E` | `call/dev01` → `emergency` |
| `T` | `call/dev01` → `toilet` |
| `H` | `call/dev01` → `house` |
| `P` | `call/dev01` → `pantry` |
| `R` | `reset/dev01` → `reset` |

**Server → ATmega8:** messages on the topic `dev01` are forwarded to the calling unit as single characters: `nurse` → `N`, `reset` → `R`, and `emer` or `emergency` → `E`.

**Repeat filtering (latest version only):**
- Server messages arriving within 3 seconds after the ESP's own publish are ignored, since they're usually an echo of it.
- A server message repeated within 3 seconds is ignored.
- The same character from the calling unit repeated within 1.5 seconds is ignored.
- The ESP retries the MQTT connection every 5 seconds without blocking, so serial input keeps being handled while it reconnects.

The **January 2026** version (`DTMAX1`) only ignores the single server message that follows its own publish. Its `R` sends an empty message to `reset/dev01`. The **older** version (`DTMAX1`, device `dev3`) forwards the first byte of every server message directly, and doesn't support `H` or `P`.

## Libraries (ESP8266)

- ESP8266WiFi (included with the ESP8266 board package)
- [PubSubClient](https://github.com/knolleary/pubsubclient)
- [ArduinoJson](https://arduinojson.org/) **version 5.x**. The QMS bridge only; it uses `StaticJsonBuffer`, which was removed in version 6.

## Notes

- The Windows `Thumbs.db` thumbnail cache files from the zip were left out.
- The Wi-Fi names and passwords above are written into the ESP sketches. Change them to match each site before uploading.
