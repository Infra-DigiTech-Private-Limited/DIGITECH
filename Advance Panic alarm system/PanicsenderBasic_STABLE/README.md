# PanicsenderBasic_STABLE — Panic Transmitter

Arduino UNO + LoRa sketch for one panic button location (floor or room). When the button is pressed it sends a `PANIC` message to the receiver. It also sends regular heartbeats so the receiver knows the unit is alive.

## Files

| File | Description |
|---|---|
| `PanicsenderBasic_STABLE.ino` | Sender sketch |
| `build/arduino.avr.uno/*.hex` | Pre-compiled firmware for an Arduino UNO |

## Set the device name

Every sender needs its own name. Change this line before you upload:

```cpp
#define DEVICE_NAME "FLOOR-01"   // change the device name here
```

Use up to 12 characters: letters, numbers, `-` or `_`. The receiver shows this name on its LCD.

## Messages sent

| Message | When |
|---|---|
| `ONLINE:FLOOR-01` | Twice at power-up |
| `HEARTBEAT:FLOOR-01` | Every 20–35 s |
| `PANIC:FLOOR-01` | On button press, sent 2 times, 0.7–1.6 s apart |

## Pins

| Pin | Use |
|---|---|
| D7 | Panic button to GND (internal pull-up, 40 ms debounce) |
| A0 | LED: on while the button is held |
| A5 | Power LED (on at start-up) |
| D10 / D9 / D2 | LoRa SS / RST / DIO0 |
| D11 / D12 / D13 | LoRa MOSI / MISO / SCK |

## Radio

433 MHz, TX power 20 dBm, SF12, 125 kHz bandwidth, coding rate 4/8, preamble 12, sync word `0xF3`, CRC on. These settings must match the receiver.

## Library

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa)

## Debug

The Serial Monitor at 9600 baud shows each message as `Sent: ...`.
