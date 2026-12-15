# Advance Panic Alarm System

A wireless panic alarm built on Arduino UNO and LoRa (433 MHz). Each floor or room has a **sender** with a panic button. A central **receiver** shows incoming calls on an I2C LCD, flashes alarm LEDs and keeps calls in a queue until staff clear them.

## Folders

| Folder | Role | Display |
|---|---|---|
| [PanicsenderBasic_STABLE](PanicsenderBasic_STABLE/) | Transmitter (one per floor or room) | — |
| [Panic_adv_recv_20x4_STABLE](Panic_adv_recv_20x4_STABLE/) | Advanced receiver: panic queue, connected-floor count, device-failure alerts | 20 × 4 I2C LCD |
| [Panic_adv_recv_final16x2](Panic_adv_recv_final16x2/) | Simpler receiver: panic queue only | 16 × 2 I2C LCD |

Use one sender per location and **one** of the two receivers.

## How it works

```
[Sender FLOOR-01] ─┐
[Sender FLOOR-02] ─┼── LoRa 433 MHz ──▶ [Receiver + LCD + LEDs]
[Sender FLOOR-nn] ─┘
```

Each sender transmits these text messages:

| Message | When |
|---|---|
| `ONLINE:<name>` | Twice at power-up |
| `HEARTBEAT:<name>` | Every 20–35 s (random spacing to avoid collisions) |
| `PANIC:<name>` | When the panic button is pressed, sent twice for reliability |

The 20×4 receiver uses `ONLINE` and `HEARTBEAT` to count connected floors. It shows `ERROR:<name> FAIL` when a sender has gone silent for 3 minutes. The 16×2 receiver reacts to `PANIC` only.

## LoRa radio settings (must match on all units)

| Setting | Value |
|---|---|
| Frequency | 433 MHz |
| Sync word | `0xF3` |
| Spreading factor | 12 |
| Bandwidth | 125 kHz |
| Coding rate | 4/8 |
| Preamble | 12 |
| CRC | On |

## LoRa module wiring (all boards)

| LoRa (SX1278 / Ra-02) | Arduino UNO |
|---|---|
| NSS / SS | D10 |
| RST | D9 |
| DIO0 | D2 |
| MOSI / MISO / SCK | D11 / D12 / D13 |
| VCC | **3.3 V** |
| GND | GND |

## Libraries

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa) by Sandeep Mistry
- LiquidCrystal_I2C (receivers only; LCD address `0x27`)
- SPI and Wire (built in)

## Build files

The `build/arduino.avr.uno/` folders hold pre-compiled `.hex` files for the sender and the 20×4 receiver. You can flash these straight to an UNO with a tool such as AVRDUDE or XLoader, without compiling.
