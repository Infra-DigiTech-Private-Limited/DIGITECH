# Panic_adv_recv_20x4_STABLE — Advanced Receiver (20×4 LCD)

Central receiver for the panic alarm system. It listens for LoRa messages from all senders and shows panic calls on a 20 × 4 I2C LCD. It also tracks how many floors are connected and warns when one stops reporting.

## Files

| File | Description |
|---|---|
| `Panic_adv_recv_20x4_STABLE.ino` | Receiver sketch |
| `build/arduino.avr.uno/*.hex` | Pre-compiled firmware for an Arduino UNO |

## LCD screen

| Row | Shows |
|---|---|
| 1 | `No Calls`, or `PANIC: <name>` (long names scroll) |
| 2 | `Controller Active`, or `Total Calls n` |
| 3 | `Connected Floors: n` |
| 4 | `System Active`, or `ERROR:<name> FAIL` |

When more than one call is waiting, the screen switches between them every 3 seconds.

## Features

- Queue of up to **15** panic calls. A repeat press from the same sender is not added twice.
- Tracks up to **20** senders through `ONLINE`, `HEARTBEAT` and `PANIC` messages.
- A sender counts as failed after **3 minutes** without a message. Newly seen senders get 45 seconds of grace first.
- If the LoRa module doesn't start, the LCD shows a service message and the receiver retries every 3 seconds.

## Pins

| Pin | Use |
|---|---|
| D6 | **Acknowledge** button to GND: clears the oldest call |
| D8 | **Master reset** button to GND: clears all calls |
| A0 | Alarm LED: blinks while calls are waiting |
| A1 | Alarm output (LED, relay or buzzer): on while calls are waiting |
| A3 | Receive LED: short blink on every message received |
| A4 / A5 | LCD SDA / SCL (I2C address `0x27`) |
| D10 / D9 / D2 | LoRa SS / RST / DIO0 |
| D11 / D12 / D13 | LoRa MOSI / MISO / SCK |

## Libraries

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa)
- LiquidCrystal_I2C

## Notes

- The start-up screen shows "Mfd by DIGITECH". The LoRa failure screen shows the service phone number, which you can change in `showLoRaError()`.
- If your LCD doesn't show text, try I2C address `0x3F` in `LiquidCrystal_I2C lcd(0x27, ...)`.
