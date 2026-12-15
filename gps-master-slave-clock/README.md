# GPS Master / Slave Clock System (LoRa)

GPS master broadcasts the time over LoRa so slave clocks change minute together. Basic SIM28 relay, low range (RA-02 + boosters) and high range (E22).

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/GPS_Master_Slave_Clock_Manual_v1.pdf](docs/user-manual/GPS_Master_Slave_Clock_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| LoRa GPS Relay (SIM28): Transmitter | [`firmware/basic-relay-sim28/transmitter`](firmware/basic-relay-sim28/transmitter) | [PDF](docs/user-manual/units/GPS_Relay_SIM28_Transmitter_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/relay-transmitter.svg) / [PDF](hardware/circuit-diagrams/relay-transmitter.pdf) |
| LoRa GPS Relay (SIM28): Clock Receiver | [`firmware/basic-relay-sim28/receiver`](firmware/basic-relay-sim28/receiver) | [PDF](docs/user-manual/units/GPS_Relay_SIM28_Receiver_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/relay-receiver.svg) / [PDF](hardware/circuit-diagrams/relay-receiver.pdf) |
| Low Range: GPS Master (STM32) | [`firmware/low-range-ra02/master-stm32`](firmware/low-range-ra02/master-stm32) | [PDF](docs/user-manual/units/GPS_Low_Range_Master_STM32_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/low-range-master-stm32.svg) / [PDF](hardware/circuit-diagrams/low-range-master-stm32.pdf) |
| Low Range: LoRa Booster | [`firmware/low-range-ra02/booster`](firmware/low-range-ra02/booster) | [PDF](docs/user-manual/units/GPS_Low_Range_Booster_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/low-range-booster.svg) / [PDF](hardware/circuit-diagrams/low-range-booster.pdf) |
| Low Range: Clock Receiver | [`firmware/low-range-ra02/clock-receiver`](firmware/low-range-ra02/clock-receiver) | [PDF](docs/user-manual/units/GPS_Low_Range_Clock_Receiver_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/low-range-clock-receiver.svg) / [PDF](hardware/circuit-diagrams/low-range-clock-receiver.pdf) |
| High Range: GPS Master (UNO + E22) | [`firmware/high-range-e22/master-uno`](firmware/high-range-e22/master-uno) | [PDF](docs/user-manual/units/GPS_High_Range_Master_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/high-range-master-uno.svg) / [PDF](hardware/circuit-diagrams/high-range-master-uno.pdf) |
| High Range: Clock Receiver (UNO + E22) | [`firmware/high-range-e22/clock-receiver`](firmware/high-range-e22/clock-receiver) | [PDF](docs/user-manual/units/GPS_High_Range_Clock_Receiver_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/high-range-clock-receiver.svg) / [PDF](hardware/circuit-diagrams/high-range-clock-receiver.pdf) |
| High Range: Master Status TFT (UNO) | [`firmware/high-range-e22/status-tft-uno`](firmware/high-range-e22/status-tft-uno) | [PDF](docs/user-manual/units/GPS_High_Range_Status_TFT_UNO_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/high-range-status-tft-uno.svg) / [PDF](hardware/circuit-diagrams/high-range-status-tft-uno.pdf) |
| High Range: Master Status TFT (STM32) | [`firmware/high-range-e22/status-tft-stm32`](firmware/high-range-e22/status-tft-stm32) | [PDF](docs/user-manual/units/GPS_High_Range_Status_TFT_STM32_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/high-range-status-tft-stm32.svg) / [PDF](hardware/circuit-diagrams/high-range-status-tft-stm32.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       ├── GPS_Master_Slave_Clock_Manual_v1.pdf
│       └── units/
│           ├── GPS_High_Range_Clock_Receiver_Manual_v1.html
│           ├── GPS_High_Range_Clock_Receiver_Manual_v1.pdf
│           ├── GPS_High_Range_Master_Manual_v1.html
│           ├── GPS_High_Range_Master_Manual_v1.pdf
│           ├── GPS_High_Range_Status_TFT_STM32_Manual_v1.html
│           ├── GPS_High_Range_Status_TFT_STM32_Manual_v1.pdf
│           ├── GPS_High_Range_Status_TFT_UNO_Manual_v1.html
│           ├── GPS_High_Range_Status_TFT_UNO_Manual_v1.pdf
│           ├── GPS_Low_Range_Booster_Manual_v1.html
│           ├── GPS_Low_Range_Booster_Manual_v1.pdf
│           ├── GPS_Low_Range_Clock_Receiver_Manual_v1.html
│           ├── GPS_Low_Range_Clock_Receiver_Manual_v1.pdf
│           ├── GPS_Low_Range_Master_STM32_Manual_v1.html
│           ├── GPS_Low_Range_Master_STM32_Manual_v1.pdf
│           ├── GPS_Relay_SIM28_Receiver_Manual_v1.html
│           ├── GPS_Relay_SIM28_Receiver_Manual_v1.pdf
│           ├── GPS_Relay_SIM28_Transmitter_Manual_v1.html
│           └── GPS_Relay_SIM28_Transmitter_Manual_v1.pdf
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
        ├── high-range-clock-receiver.pdf
        ├── high-range-clock-receiver.svg
        ├── high-range-master-uno.pdf
        ├── high-range-master-uno.svg
        ├── high-range-status-tft-stm32.pdf
        ├── high-range-status-tft-stm32.svg
        ├── high-range-status-tft-uno.pdf
        ├── high-range-status-tft-uno.svg
        ├── low-range-booster.pdf
        ├── low-range-booster.svg
        ├── low-range-clock-receiver.pdf
        ├── low-range-clock-receiver.svg
        ├── low-range-master-stm32.pdf
        ├── low-range-master-stm32.svg
        ├── relay-receiver.pdf
        ├── relay-receiver.svg
        ├── relay-transmitter.pdf
        └── relay-transmitter.svg
```
