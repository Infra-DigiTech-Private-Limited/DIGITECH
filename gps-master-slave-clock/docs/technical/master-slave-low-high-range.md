# GPS Master / Slave Clock System: Low Range and High Range

A GPS-synchronised master/slave clock system. A **master** reads GPS time and converts it to IST. Once a minute, just before second :00, it broadcasts the next minute over LoRa. Every **slave** clock receives the time and loads it into its clock hardware, so all clocks change minute at the same moment.

There are two versions:

| Folder | Range | Radio | GPS |
|---|---|---|---|
| [master and slave gps-sim22-loraRA02](master%20and%20slave%20gps-sim22-loraRA02/) | **Low range**: extended with up to 4 boosters | RA-02 (SX1278) | SIM28 |
| [Master_slave_clk_gpsNEOM9N_LoraE22](Master_slave_clk_gpsNEOM9N_LoraE22/) | **High range**: high-power module, no boosters | Ebyte E22 (UART) | u-blox NEO-M9N (with PPS) |

---

## Low range: SIM28 GPS + RA-02 LoRa + boosters

```
[SIM28 GPS] → [STM32 MASTER + TFT] ── LoRa ──▶ [CLOCK_RX] → clock
                                     └──▶ [BOOSTER 0..3] ── LoRa ──▶ [CLOCK_RX] → clock (out of master's range)
```

| Sketch | Board | Role |
|---|---|---|
| `stm for master lora and tft/MASTER_SYNC` | STM32F103C8T6 (Blue Pill) | GPS master with an ILI9341 status TFT and LoRa transmitter |
| `Booster/BOOSTER_SYNC` | Arduino UNO / Nano | Repeater that re-broadcasts the master's packet to extend range |
| `Lora-RA02-328-Receiver_for display/CLOCK_RX_SYNC` | Arduino UNO / Nano (ATmega328) | Slave receiver that passes the time to the clock |

### Timing

- The master works out its own one-second tick from the GPS NMEA data (it uses no PPS pin). It re-aligns to GPS every second, so it doesn't drift.
- The master starts transmitting at **:58.441** (`FIRE_BEFORE_00_MS = 1559.0`).
- Each booster re-sends the packet after its own time slot (`BOOSTER_ID` × 50 ms, plus the time the packet takes to send). It adds that delay, in 10 ms units, to the packet's `SS` digits.
- Each slave reads `SS`, works out when the master started sending, and acts exactly **700 ms** later (`NET_ACT_DELAY_MS`), at **:59.141**. A clock right next to the master and a clock behind 4 boosters therefore update at the same instant.
- The LEDs on every booster and slave blink at that same instant once a minute, which gives a visual sync check.
- Copies of the same minute that arrive later (for example via another booster) are ignored for 30 seconds.

> **Must match:** `FIRE_BEFORE_00_MS = 1559.0` on the master and `NET_ACT_DELAY_MS = 700` on every booster and clock. To use a clock with an older master (`895.0`), set `NET_ACT_DELAY_MS` to `0`.

> **Before uploading each booster,** give it a different `BOOSTER_ID` (0, 1, 2 or 3).

### Master pins (STM32F103C8T6)

| Device | Pins |
|---|---|
| RA-02 LoRa (SPI1) | NSS PB12, RST PB0, DIO0 PA1, SCK/MISO/MOSI PA5/PA6/PA7 |
| ILI9341 TFT (SPI2) | CS PA4, DC PB10, RST PB1, SCK/MISO/MOSI PB13/PB14/PB15 |
| SIM28 GPS | `Serial1` RX PA10 (9600 baud) |

### Booster pins (UNO / Nano)

RA-02: NSS D10, RST D9, DIO0 D2, SPI D11/D12/D13, **3.3 V**. LEDs: RX on A0, TX on A1.

### Clock receiver pins (UNO / Nano)

RA-02: NSS D10, RST D9, DIO0 D2, SPI D11/D12/D13, **3.3 V**. LED on A1. If the LED blinks fast all the time after power-on, the RA-02 was not detected (check the wiring and the 3.3 V supply).

---

## High range: NEO-M9N GPS + E22 LoRa

```
[NEO-M9N GPS (I2C + PPS)] → [UNO TX: GPS_E22_TX_UPDT] ── E22 LoRa ──▶ [UNO RX: rx_udt] → clock
                                       │ Serial 9600
                                       └──▶ [Status TFT: rece_tft (UNO) or stm32masterprogram (STM32)]
```

| Sketch | Board | Role |
|---|---|---|
| `GPS_E22_TX_UPDT` | Arduino UNO | GPS master: reads GPS time over I2C, uses the PPS pulse, transmits over E22, and sends status to the TFT |
| `rece_tft` | Arduino UNO + MCUFRIEND TFT shield | Master status display (time, GPS and LoRa health) |
| `tft using stm32/stm32masterprogram` | STM32F103C8T6 + ILI9341 | The same master status display on STM32 (use this **or** `rece_tft`) |
| `rx_udt` | Arduino UNO | Slave receiver that passes the time to the clock |

### Timing

- The GPS **PPS** pulse (D2, rising edge) gives an exact one-second tick.
- The master transmits `HHMM00` for the next minute at **:59.105** (`FIRE_BEFORE_00_MS = 895.0`).
- If GPS has no valid time for 30 minutes, or the PPS stops for 5 seconds, the master reports a GPS failure.

### Master → status TFT messages (Serial, 9600 baud)

The TFT shows the time from these messages and uses the forwarded `PPS` lines as its one-second clock.

| Message | Meaning |
|---|---|
| `PPS` | One-second tick |
| `SYNC:HHMMSS` | Set the TFT's time (applied on the next PPS) |
| `GPS_OK` / `GPS_SEARCHING` / `GPS_FAIL` | GPS status |
| `LORA_INIT` / `LORA_OK` / `LORA_FAIL` | E22 status |
| `HEALTH:GPS_OK,TX_OK` | Health report every 30 seconds |

### Master pins (GPS_E22_TX_UPDT, UNO)

| Device | Pins |
|---|---|
| NEO-M9N GPS | I2C SDA A4 / SCL A5, PPS → D2 |
| E22 LoRa (SoftwareSerial) | UNO RX D8 ← E22 TXD, UNO TX D9 → E22 RXD, AUX D7, M0 D6, M1 D5 |
| Status TFT | UNO TX (D1) → TFT board RX (UNO D0 for `rece_tft`, PA10 for `stm32masterprogram`) |

The STM32 status TFT (`stm32masterprogram`) uses ILI9341 pins CS PA4, DC PB1, RST PB0, on SPI1 (PA5/PA6/PA7).

### Slave pins (rx_udt, UNO)

The E22 is wired the same as on the master: RX D8, TX D9, AUX D7, M0 D6, M1 D5. LED on A1.

### E22 configuration

At start-up, both the master and the slave write the same settings into the E22 (`E22_CONFIG`):

| Setting | Value |
|---|---|
| Address / network ID | `0x0000` / `0x00` |
| UART | 9600 baud, 8N1 (REG0 `0x62`) |
| Channel | `0x12` (18) |
| Mode | Transparent |

To keep two systems from interfering with each other, change the channel (or the network ID) on **both** the master and the slave.

---

## Clock handshake (both versions)

Each slave receiver (`CLOCK_RX_SYNC` / `rx_udt`) talks to the clock's own controller over Serial at **9600 baud**:

1. The receiver sends `A`.
2. The clock replies `A`. The receiver waits up to 2 seconds for this, then gives up.
3. The receiver sends the time `HHMM00`, followed by `B`.

## Build files

`GPS_E22_TX_UPDT`, `rece_tft` and `rx_udt` each include `build/arduino.avr.uno/` with pre-compiled `.hex` files, ready to flash with AVRDUDE or XLoader.

## Libraries

- **RA-02 sketches:** [LoRa](https://github.com/sandeepmistry/arduino-LoRa) by Sandeep Mistry
- **STM32 sketches:** STM32duino core, Adafruit GFX, Adafruit ILI9341
- **GPS_E22_TX_UPDT:** SparkFun u-blox GNSS Arduino Library (`SparkFun_Ublox_Arduino_Library.h`), Wire, SoftwareSerial
- **rece_tft:** Adafruit GFX, MCUFRIEND_kbv
- **rx_udt:** SoftwareSerial (built in)
