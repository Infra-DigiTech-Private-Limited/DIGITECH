# NCS (7-Segment): LoRa Nurse Call System

A wireless nurse call system using LoRa (433 MHz). Each bed or room has a **transmitter** with Call, Emergency and Reset buttons. A **receiver** passes each call code over serial to the 7-segment display or annunciator controller.

## Folder contents

| Path | Purpose |
|---|---|
| [LoraNCStrans_hybrid_power_battery](LoraNCStrans_hybrid_power_battery/) | Transmitter (one per bed or room), Arduino UNO/Nano |
| [LoraNCSrecv_reliable](LoraNCSrecv_reliable/) | Receiver at the display, Arduino UNO/Nano. Includes pre-compiled `.hex` files in `build/`. |
| `rearranged_256_button_codes.txt` | Full code table: SERIES 001–256 × CALL / EMERGENCY / TOILET / RESET |
| `CODE.txt` | The same 256-series codes as an assembler `DB` table (the display controller's source format) |

## How it works

```
[Transmitter SERIES 001] ─┐
[Transmitter SERIES 002] ─┼── LoRa 433 MHz ──▶ [Receiver] ── TX, 2400 baud ──▶ [7-segment display controller]
[Transmitter SERIES nnn] ─┘
```

1. A button press on a transmitter sends its code over LoRa **3 times**, 80 ms apart.
2. The receiver prints every packet it gets on its serial TX pin at **2400 baud**, **3 times**, 120 ms apart.
3. The display controller decodes the series number and the button.

## Code format

Each code is 6 bytes written as hex text inside brackets, for example `(AA5555AAA555)`:

| Bytes | Meaning |
|---|---|
| 1–4 | Series number (bed or room ID). See `rearranged_256_button_codes.txt`. |
| 5–6 | Button: `A5 55` = Call, `5A 55` = Emergency, `55 A5` = Toilet, `55 5A` = Reset |

These are the same codes that [Call_Bell_System_NCS_Sev](../Call_Bell_System_NCS_Sev/) sends.

**Each transmitter needs its own series.** The sketch currently has **SERIES 001** written into it (`CALL_MSG`, `RESET_MSG` and `EMERGENCY_MSG`). Before uploading to each unit, replace these three codes with that unit's codes from the table. The transmitter does not send the Toilet code.

## Transmitter

| Pin | Use |
|---|---|
| D7 | Button 1: **Call** |
| D8 | Button 3: **Emergency** (works only after a Call) |
| D6 | Button 2: **Reset** |
| A0 | Sticker LED |
| A1 | Door indicator LED |

Emergency works only after Call has been pressed. Reset cancels it, so Emergency then needs another Call first.

Set `BATTERY_OPERATED` at the top of the sketch:

| Mode | `BATTERY_OPERATED` | LED behaviour | Call state |
|---|---|---|---|
| Battery | `true` (default) | Sticker LED is on only while a button is held, to save power | Saved in EEPROM, so it survives the battery being changed or the unit resetting |
| Mains power | `false` | After Call, both LEDs stay on. After Emergency, both blink. After Reset, both turn off. | Kept in RAM only |

## Receiver

The receiver sends each LoRa packet on its serial TX pin (2400 baud) to the display controller, 3 times. It also puts the radio back into receive mode every 5 seconds, so it keeps listening even if the radio gets stuck.

Because the transmitter sends 3 times and the receiver repeats each packet 3 times, the display can get up to **9 copies** of each press. The display controller should treat repeated codes as a single press.

## LoRa settings (same on both units)

| Setting | Value |
|---|---|
| Frequency | 433 MHz |
| Sync word | `0xF3` |
| Spreading factor | 7 |
| Bandwidth | 125 kHz |
| Coding rate | 4/5 |

## LoRa module wiring (both units)

| LoRa (SX1278 / Ra-02) | Arduino UNO / Nano |
|---|---|
| NSS / SS | D10 |
| RST | D9 |
| DIO0 | D2 |
| MOSI / MISO / SCK | D11 / D12 / D13 |
| VCC | **3.3 V** |
| GND | GND |

## Libraries

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa) by Sandeep Mistry
- SPI and EEPROM (built in)
