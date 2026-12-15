# Wireless Nurse Call System (LoRa, 7-Segment)

Bed / room calling units send Call, Emergency and Reset over LoRa to a receiver that feeds the 7-segment display controller.

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/Wireless_Nurse_Call_LoRa_Manual_v1.pdf](docs/user-manual/Wireless_Nurse_Call_LoRa_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| LoRa Nurse Call: Bed / Room Transmitter | [`firmware/transmitter`](firmware/transmitter) | [PDF](docs/user-manual/units/NCS_LoRa_Bed_Transmitter_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/bed-transmitter.svg) / [PDF](hardware/circuit-diagrams/bed-transmitter.pdf) |
| LoRa Nurse Call: Display Receiver | [`firmware/receiver`](firmware/receiver) | [PDF](docs/user-manual/units/NCS_LoRa_Display_Receiver_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/display-receiver.svg) / [PDF](hardware/circuit-diagrams/display-receiver.pdf) |
| LoRa Nurse Call: Node / Gateway (Experimental) | [`firmware/experimental/node-gateway-ack`](firmware/experimental/node-gateway-ack) | [PDF](docs/user-manual/units/NCS_LoRa_Node_Gateway_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/node-gateway-ack.svg) / [PDF](hardware/circuit-diagrams/node-gateway-ack.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       ├── Wireless_Nurse_Call_LoRa_Manual_v1.pdf
│       └── units/
│           ├── NCS_LoRa_Bed_Transmitter_Manual_v1.html
│           ├── NCS_LoRa_Bed_Transmitter_Manual_v1.pdf
│           ├── NCS_LoRa_Display_Receiver_Manual_v1.html
│           ├── NCS_LoRa_Display_Receiver_Manual_v1.pdf
│           ├── NCS_LoRa_Node_Gateway_Manual_v1.html
│           └── NCS_LoRa_Node_Gateway_Manual_v1.pdf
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
        ├── bed-transmitter.pdf
        ├── bed-transmitter.svg
        ├── display-receiver.pdf
        ├── display-receiver.svg
        ├── node-gateway-ack.pdf
        └── node-gateway-ack.svg
```
