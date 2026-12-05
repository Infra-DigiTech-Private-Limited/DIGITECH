# LoRa GPS Clock (SIM28 GPS over LoRa)

This project sends GPS time from one place to several clocks over LoRa (433 MHz). A **transmitter** with a SIM28 GPS module reads the GPS time and broadcasts it. Each **receiver** passes the time on to its clock display over serial. This lets clocks indoors, where GPS has no signal, keep accurate GPS time.

## Folders

| Folder | Role | Board |
|---|---|---|
| [new gps sim28 TRANSMITTER/GPS_UPDATED](new%20gps%20sim28%20TRANSMITTER/GPS_UPDATED/) | Reads the GPS and broadcasts the time over LoRa | Arduino UNO |
| [new sim28 gps RECEIVER/clock_slave_updated](new%20sim28%20gps%20RECEIVER/clock_slave_updated/) | Receives the time over LoRa and sends it to the clock | Arduino UNO |

Use one transmitter and as many receivers as you need.

## How it works

```
[SIM28 GPS] ─TX→RX 9600─▶ [UNO transmitter] ── LoRa 433 MHz ──▶ [UNO receiver] ─TX 9600─▶ [Clock display]
                                                     └────────────▶ [UNO receiver] ─TX 9600─▶ [Clock display]
```

**Transmitter**
1. Reads `$GPRMC` sentences from the GPS on the serial port (9600 baud).
2. Builds a shorter, fixed sentence that keeps the GPS **time**, **date** and **fix status** (`A` = valid, `V` = not valid), adds a fixed location, and recalculates the checksum:
   ```
   $GPRGC,<hhmmss.ss>,<A|V>,1256.272906,N,07732.432343,E,0.31,68.71,<ddmmyy>,,,A,V*<checksum>
   ```
   The sentence ID is **`GPRGC`**, not `GPRMC`. The clock firmware must expect this name.
3. Broadcasts the sentence over LoRa and also prints it on the serial port.
4. Flashes the LED on A1 for 200 ms each time it sends with a valid GPS fix.

**Receiver**
1. Prints each LoRa packet it receives on the serial TX pin (9600 baud), which goes to the clock display.
2. Flashes the LED on A1 for 200 ms when the packet's fix status is `A` (valid).

## Wiring (both boards)

| LoRa (SX1278 / Ra-02) | Arduino UNO |
|---|---|
| NSS / SS | D10 |
| RST | D9 |
| DIO0 | D2 |
| MOSI / MISO / SCK | D11 / D12 / D13 |
| VCC | **3.3 V** |
| GND | GND |

| Other | Transmitter | Receiver |
|---|---|---|
| Serial | GPS TX → UNO RX (D0) | UNO TX (D1) → clock display RX |
| Status LED | A1 | A1 |

Disconnect anything wired to D0/D1 while uploading.

## LoRa settings

| Setting | Value |
|---|---|
| Frequency | 433 MHz |
| Other settings | Library defaults (SF7, 125 kHz bandwidth) |
| Sync word | See the note below |

## Libraries

- [LoRa](https://github.com/sandeepmistry/arduino-LoRa) by Sandeep Mistry
- SPI (built in)

## Build files

Each sketch folder has `build/arduino.avr.uno/` with pre-compiled `.hex` files. You can flash these straight to an UNO with AVRDUDE or XLoader, without compiling.

## Note: sync word

Both sketches call `LoRa.setSyncWord(0xF3)` **before** `LoRa.begin()`. `begin()` resets the radio, so the 0xF3 setting is lost and both sides actually use the default sync word, `0x12`. The transmitter and receiver still work together because both behave the same way. However, the panic alarm systems in this repo set `0xF3` correctly, so these clocks are not on the same sync word as those systems.

If you move `setSyncWord(0xF3)` after `LoRa.begin()`, change it on **both** sketches and reflash every unit, including from the pre-compiled `.hex` files.
