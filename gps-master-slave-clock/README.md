# GPS Master / Slave Clock System (LoRa)

GPS master broadcasts the time over LoRa so slave clocks change minute together. Basic SIM28 relay, low range (RA-02 + boosters) and high range (E22).

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/GPS_Master_Slave_Clock_Manual_v1.pdf](docs/user-manual/GPS_Master_Slave_Clock_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/basic-relay-sim28/transmitter/GPS_UPDATED`](firmware/basic-relay-sim28/transmitter/GPS_UPDATED) | Arduino UNO | SIM28 GPS sentence relay, transmitter |
| [`firmware/basic-relay-sim28/receiver/clock_slave_updated`](firmware/basic-relay-sim28/receiver/clock_slave_updated) | Arduino UNO | Relay receiver |
| [`firmware/low-range-ra02/master-stm32/MASTER_SYNC`](firmware/low-range-ra02/master-stm32/MASTER_SYNC) | STM32F103C8T6 | Low-range master + TFT |
| [`firmware/low-range-ra02/booster/BOOSTER_SYNC`](firmware/low-range-ra02/booster/BOOSTER_SYNC) | Arduino UNO / Nano | Booster (repeater), ID 0-3 |
| [`firmware/low-range-ra02/clock-receiver/CLOCK_RX_SYNC`](firmware/low-range-ra02/clock-receiver/CLOCK_RX_SYNC) | Arduino UNO / Nano | Low-range clock receiver |
| [`firmware/high-range-e22/master-uno/GPS_E22_TX_UPDT`](firmware/high-range-e22/master-uno/GPS_E22_TX_UPDT) | Arduino UNO | High-range master (NEO-M9N + PPS + E22) |
| [`firmware/high-range-e22/clock-receiver/rx_udt`](firmware/high-range-e22/clock-receiver/rx_udt) | Arduino UNO | High-range clock receiver |
| [`firmware/high-range-e22/status-tft-uno/rece_tft`](firmware/high-range-e22/status-tft-uno/rece_tft) | Arduino UNO + MCUFRIEND | Master status TFT |
| [`firmware/high-range-e22/status-tft-stm32/stm32masterprogram`](firmware/high-range-e22/status-tft-stm32/stm32masterprogram) | STM32F103C8T6 | Master status TFT (alternative) |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Known issues

- Basic SIM28 relay calls `setSyncWord(0xF3)` before `LoRa.begin()`, so it actually runs on sync word 0x12. See docs/technical/basic-relay-sim28.md.

## Repository layout

```
gps-master-slave-clock/
├── README.md
├── docs/
│   ├── technical/
│   │   ├── basic-relay-sim28.md
│   │   └── master-slave-low-high-range.md
│   └── user-manual/
│       ├── GPS_Master_Slave_Clock_Manual_v1.html
│       └── GPS_Master_Slave_Clock_Manual_v1.pdf
├── firmware/
│   ├── basic-relay-sim28/
│   │   ├── receiver/
│   │   │   ├── clock_slave_updated/
│   │   │   │   └── clock_slave_updated.ino
│   │   │   └── release/
│   │   │       ├── clock_slave_updated.ino.hex
│   │   │       └── clock_slave_updated.ino.with_bootloader.hex
│   │   └── transmitter/
│   │       ├── GPS_UPDATED/
│   │       │   └── GPS_UPDATED.ino
│   │       └── release/
│   │           ├── GPS_UPDATED.ino.hex
│   │           └── GPS_UPDATED.ino.with_bootloader.hex
│   ├── high-range-e22/
│   │   ├── clock-receiver/
│   │   │   ├── release/
│   │   │   │   ├── rx_udt.ino.hex
│   │   │   │   └── rx_udt.ino.with_bootloader.hex
│   │   │   └── rx_udt/
│   │   │       └── rx_udt.ino
│   │   ├── master-uno/
│   │   │   ├── GPS_E22_TX_UPDT/
│   │   │   │   └── GPS_E22_TX_UPDT.ino
│   │   │   └── release/
│   │   │       ├── GPS_E22_TX_UPDT.ino.hex
│   │   │       └── GPS_E22_TX_UPDT.ino.with_bootloader.hex
│   │   ├── status-tft-stm32/
│   │   │   └── stm32masterprogram/
│   │   │       └── stm32masterprogram.ino
│   │   └── status-tft-uno/
│   │       ├── rece_tft/
│   │       │   └── rece_tft.ino
│   │       └── release/
│   │           ├── rece_tft.ino.hex
│   │           └── rece_tft.ino.with_bootloader.hex
│   └── low-range-ra02/
│       ├── booster/
│       │   └── BOOSTER_SYNC/
│       │       └── BOOSTER_SYNC.ino
│       ├── clock-receiver/
│       │   └── CLOCK_RX_SYNC/
│       │       └── CLOCK_RX_SYNC.ino
│       └── master-stm32/
│           └── MASTER_SYNC/
│               └── MASTER_SYNC.ino
└── hardware/
    ├── GPS_Master_Slave_Clock_Circuit_Diagrams_v1.pdf
    ├── README.md
    └── circuit-diagrams/
        ├── high-range-clock-receiver.svg
        ├── high-range-master-uno.svg
        ├── high-range-status-tft-stm32.svg
        ├── low-range-booster.svg
        ├── low-range-clock-receiver.svg
        ├── low-range-master-stm32.svg
        ├── relay-receiver.svg
        └── relay-transmitter.svg
```
