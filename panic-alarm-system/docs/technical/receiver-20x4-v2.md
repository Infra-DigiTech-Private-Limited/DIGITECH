# Panic Alarm Receiver v2 (20 × 4 LCD)

A receiver for the LoRa panic alarm system, using an Arduino UNO, an RA-02 LoRa module, and a 20 × 4 I2C LCD. It receives `PANIC:<name>` messages from the panic senders, keeps them in a queue, shows them on the LCD, and lights alarm LEDs until staff clear them.

It works with the senders in [Advance Panic alarm system](../Advance%20Panic%20alarm%20system/) (`PanicsenderBasic_STABLE`), which use the same LoRa settings.

## How it works

```
[Sender FLOOR-01] ─┐
[Sender FLOOR-02] ─┼── LoRa 433 MHz ──▶ [Receiver + 20×4 LCD + LEDs + 2 buttons]
[Sender FLOOR-nn] ─┘
```

- Only messages starting with `PANIC:` are accepted. Any other message, such as `ONLINE` or `HEARTBEAT`, is ignored.
- Each new call joins a queue that holds up to **20** calls. A repeat call from a location that's already in the queue is ignored. If the queue is full, the LCD shows `EMERGENCY! Queue Full`.
- When there is more than one call, the LCD cycles through them every 3 seconds. Names too long for the screen scroll across it.

### LCD layout

```
Total Calls :2
Showing 1 of 2
PANIC:FLOOR-01
B6 Ack P8 Reset
```

When there are no calls, it shows `No Panic Calls / System Normal`.

### Buttons

| Button | Pin | Action |
|---|---|---|
| Acknowledge | D6 to GND | Clears the **oldest** call in the queue (one call per press) |
| Master reset | D8 to GND | Clears **all** calls and shows `MASTER RESET / All calls cleared` for 1.5 seconds |

### LEDs

| Pin | Behaviour |
|---|---|
| A1 | On steadily while any call is in the queue |
| A0 | Blinks (500 ms) while any call is in the queue |
| A3 | Flashes twice each time a new call arrives |

## Wiring

| Device | Arduino UNO |
|---|---|
| RA-02 NSS / RST / DIO0 | D10 / D9 / D2 |
| RA-02 MOSI / MISO / SCK | D11 / D12 / D13 |
| RA-02 VCC | **3.3 V** |
| LCD 20×4 I2C (address `0x27`) | SDA A4, SCL A5 |

## LoRa settings (must match the senders)

| Setting | Value |
|---|---|
| Frequency | 433 MHz |
| Sync word | `0xF3` |
| Spreading factor | 12 |
| Bandwidth | 125 kHz |
| Coding rate | 4/8 |
| Preamble | 12 |
| CRC | On |

## Compared with `Panic_adv_recv_20x4_STABLE`

This receiver adds a master reset button, a light for new calls, scrolling for long names, and an ignore rule for repeat calls. However, it does **not** count connected floors or show device-failure alerts (`ONLINE` / `HEARTBEAT`), which the STABLE receiver does.

## Libraries

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa) by Sandeep Mistry
- LiquidCrystal_I2C
- SPI and Wire (built in)
