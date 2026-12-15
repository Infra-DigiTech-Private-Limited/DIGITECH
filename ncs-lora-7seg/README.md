# Wireless Nurse Call System (LoRa, 7-Segment)

Bed / room calling units send Call, Emergency and Reset over LoRa to a receiver that feeds the 7-segment display controller.

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/Wireless_Nurse_Call_LoRa_Manual_v1.pdf](docs/user-manual/Wireless_Nurse_Call_LoRa_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/transmitter/LoraNCStrans_hybrid_power_battery`](firmware/transmitter/LoraNCStrans_hybrid_power_battery) | Arduino UNO / Nano | Bed / room transmitter (battery or mains) |
| [`firmware/receiver/LoraNCSrecv_reliable`](firmware/receiver/LoraNCSrecv_reliable) | Arduino UNO / Nano | Receiver at the display |
| [`firmware/experimental/node-gateway-ack/power`](firmware/experimental/node-gateway-ack/power) | ATmega328 | Acknowledged node / gateway. Incomplete: 4 header files missing |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Known issues

- `power` sketch is missing debug.h, nurse.h, wireless.h, scheduler.h and will not compile. `#define BATTERY 0` still builds battery mode. See docs/technical/node-gateway-ack.md.

## Repository layout

```
ncs-lora-7seg/
├── README.md
├── docs/
│   ├── code-tables/
│   │   ├── CODE.txt
│   │   └── rearranged_256_button_codes.txt
│   ├── technical/
│   │   ├── lora-ncs.md
│   │   └── node-gateway-ack.md
│   └── user-manual/
│       ├── Wireless_Nurse_Call_LoRa_Manual_v1.html
│       └── Wireless_Nurse_Call_LoRa_Manual_v1.pdf
├── firmware/
│   ├── experimental/
│   │   └── node-gateway-ack/
│   │       └── power/
│   │           ├── README.md
│   │           └── power.ino
│   ├── receiver/
│   │   ├── LoraNCSrecv_reliable/
│   │   │   └── LoraNCSrecv_reliable.ino
│   │   └── release/
│   │       ├── LoraNCSrecv_reliable.ino.hex
│   │       └── LoraNCSrecv_reliable.ino.with_bootloader.hex
│   └── transmitter/
│       └── LoraNCStrans_hybrid_power_battery/
│           └── LoraNCStrans_hybrid_power_battery.ino
└── hardware/
    ├── README.md
    ├── Wireless_Nurse_Call_LoRa_Circuit_Diagrams_v1.pdf
    └── circuit-diagrams/
        ├── bed-transmitter.svg
        └── display-receiver.svg
```
