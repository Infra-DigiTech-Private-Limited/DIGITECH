# Basic Panic Alarm System (Old Age Home)

A simple wireless panic alarm built on Arduino UNO and LoRa (433 MHz). A resident presses the panic button on a **sender**. The **receiver** at the staff desk turns on an alarm LED, and it stays on until staff press the reset button.

This is the basic version. It has no display, queue, or device monitoring. For those, see [Advance Panic alarm system](../Advance%20Panic%20alarm%20system/).

## Folders

| Folder | Role |
|---|---|
| [PanicsenderBasic](PanicsenderBasic/) | Transmitter with panic button (one per room or floor) |
| [panicRecievBasic](panicRecievBasic/) | Receiver with alarm LED and reset button (staff desk) |

## How it works

```
[Sender FLOOR-01] ─┐
[Sender FLOOR-02] ─┼── LoRa 433 MHz ──▶ [Receiver: alarm LED + reset button]
[Sender FLOOR-nn] ─┘
```

1. A resident presses the panic button on the sender.
2. While the button is held, the sender repeatedly transmits `PANIC:FLOOR-01` and lights its "sending" LED.
3. The receiver gets the message, prints it on the Serial Monitor (9600 baud), and turns the alarm LED on.
4. Staff press the reset button on the receiver to turn the alarm LED off.

**Setting the location name:** each sender needs its own name. In `PanicsenderBasic.ino`, change `"PANIC:FLOOR-01"` (for example, to `FLOOR-02` or `ROOM-12`) before uploading.

## Sender pins (PanicsenderBasic)

| Pin | Use |
|---|---|
| D7 | Panic push button to GND (internal pull-up) |
| A5 | "Sending" LED, on while the button is pressed |
| A0 | Power LED, on after start-up |

## Receiver pins (panicRecievBasic)

| Pin | Use |
|---|---|
| A1 | Alarm LED, on when a panic message arrives |
| D6 | Reset push button to GND (internal pull-up), turns the alarm LED off |

## LoRa module wiring (both boards)

| LoRa (SX1278 / Ra-02) | Arduino UNO |
|---|---|
| NSS / SS | D10 |
| RST | D9 |
| DIO0 | D2 |
| MOSI / MISO / SCK | D11 / D12 / D13 |
| VCC | **3.3 V** |
| GND | GND |

## LoRa radio settings (sender)

| Setting | Value |
|---|---|
| Frequency | 433 MHz |
| Sync word | `0xF3` |
| TX power | 20 dBm |
| Spreading factor | 12 |
| Bandwidth | 125 kHz |
| Coding rate | 4/8 |
| Preamble | 12 |
| CRC | On |

The receiver must use the same settings. See the known issues below.

## Libraries

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa) by Sandeep Mistry
- SPI (built in)

## Build files

`PanicsenderBasic/build/arduino.avr.uno/` holds a pre-compiled `.hex` file for the sender. It uses the name `FLOOR-01`. You can flash it straight to an UNO with a tool such as AVRDUDE or XLoader, without compiling. There is no pre-compiled file for the receiver.

## Known issues (receiver code)

- **Does not compile:** `loop()` in `panicRecievBasic.ino` has an extra `}` after the packet-handling block. Remove it so that the button-reading code stays inside `loop()`.
- **Radio settings missing:** the receiver only calls `LoRa.begin(433E6)`, so it uses the library defaults (sync word `0x12`, spreading factor 7). These do not match the sender, and no messages will be received. After `LoRa.begin`, add the same `setSyncWord`, `setSpreadingFactor`, `setSignalBandwidth`, `setCodingRate4`, `setPreambleLength` and `enableCrc` calls that the sender uses.
- `LED` (A0) and `LED1` (A5) are declared in the receiver code but never used.
