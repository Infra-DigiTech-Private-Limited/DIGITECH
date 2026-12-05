# Panic_adv_recv_final16x2 — Receiver (16×2 LCD)

A simpler central receiver for the panic alarm system, using a 16 × 2 I2C LCD. It shows queued panic calls and drives the alarm LEDs. Unlike the 20×4 version, it doesn't track heartbeats or connected floors.

## Files

| File | Description |
|---|---|
| `Panic_adv_recv_final16x2.ino` | Receiver sketch |

## Features

- Accepts only messages that start with `PANIC:`.
- Queue of up to **20** calls. When more than one call is waiting, the screen switches between them every 3 seconds, and long names scroll.
- Shows `EMERGENCY!` when the queue is full.
- The master reset clears all calls and shows `MASTER RESET / All cleared`.

## Pins

| Pin | Use |
|---|---|
| D6 | **Acknowledge** button to GND: clears the oldest call |
| D8 | **Master reset** button to GND: clears all calls |
| A0 | Alarm LED |
| A1 | Alarm output (LED, relay or buzzer) |
| A3 | Receive LED |
| A4 / A5 | LCD SDA / SCL (I2C address `0x27`) |
| D10 / D9 / D2 | LoRa SS / RST / DIO0 |
| D11 / D12 / D13 | LoRa MOSI / MISO / SCK |

## LCD size

The sketch is set up for a 16 × 2 display:

```cpp
#define LCD_COLS 16
#define LCD_ROWS 2
```

For a 20 × 4 display, use [`../Panic_adv_recv_20x4_STABLE`](../Panic_adv_recv_20x4_STABLE/) instead.

## Libraries

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa)
- LiquidCrystal_I2C
