# Wireless Panic Alarm System (LoRa)

Panic button senders and a staff-desk receiver over LoRa 433 MHz. Basic (old age home) and advanced (LCD, queue, heartbeat) editions.

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/Panic_Alarm_System_Manual_v1.pdf](docs/user-manual/Panic_Alarm_System_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| Panic Alarm (Basic): Sender | [`firmware/basic/sender`](firmware/basic/sender) | [PDF](docs/user-manual/units/Panic_Basic_Sender_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/basic-sender.svg) / [PDF](hardware/circuit-diagrams/basic-sender.pdf) |
| Panic Alarm (Basic): Receiver | [`firmware/basic/receiver`](firmware/basic/receiver) | [PDF](docs/user-manual/units/Panic_Basic_Receiver_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/basic-receiver.svg) / [PDF](hardware/circuit-diagrams/basic-receiver.pdf) |
| Panic Alarm (Advanced): Sender | [`firmware/advanced/sender`](firmware/advanced/sender) | [PDF](docs/user-manual/units/Panic_Advanced_Sender_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/advanced-sender.svg) / [PDF](hardware/circuit-diagrams/advanced-sender.pdf) |
| Panic Alarm (Advanced): Receiver 20x4 | [`firmware/advanced/receiver-20x4`](firmware/advanced/receiver-20x4) | [PDF](docs/user-manual/units/Panic_Advanced_Receiver_20x4_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/advanced-receiver-20x4.svg) / [PDF](hardware/circuit-diagrams/advanced-receiver-20x4.pdf) |
| Panic Alarm (Advanced): Receiver 16x2 | [`firmware/advanced/receiver-16x2`](firmware/advanced/receiver-16x2) | [PDF](docs/user-manual/units/Panic_Advanced_Receiver_16x2_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/advanced-receiver-16x2.svg) / [PDF](hardware/circuit-diagrams/advanced-receiver-16x2.pdf) |
| Panic Alarm (Advanced): Receiver 20x4 v2 | [`firmware/advanced/receiver-20x4-v2`](firmware/advanced/receiver-20x4-v2) | [PDF](docs/user-manual/units/Panic_Advanced_Receiver_20x4_v2_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/advanced-receiver-20x4-v2.svg) / [PDF](hardware/circuit-diagrams/advanced-receiver-20x4-v2.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Known issues

- Basic receiver `panicRecievBasic` does not compile (extra `}`) and lacks the sender's radio settings. See docs/technical/basic-system.md.

## Repository layout

```
panic-alarm-system/
├── README.md
├── docs/
│   ├── technical/
│   │   ├── advanced-system.md
│   │   ├── basic-system.md
│   │   └── receiver-20x4-v2.md
│   └── user-manual/
│       ├── Panic_Alarm_System_Manual_v1.html
│       ├── Panic_Alarm_System_Manual_v1.pdf
│       └── units/
│           ├── Panic_Advanced_Receiver_16x2_Manual_v1.html
│           ├── Panic_Advanced_Receiver_16x2_Manual_v1.pdf
│           ├── Panic_Advanced_Receiver_20x4_Manual_v1.html
│           ├── Panic_Advanced_Receiver_20x4_Manual_v1.pdf
│           ├── Panic_Advanced_Receiver_20x4_v2_Manual_v1.html
│           ├── Panic_Advanced_Receiver_20x4_v2_Manual_v1.pdf
│           ├── Panic_Advanced_Sender_Manual_v1.html
│           ├── Panic_Advanced_Sender_Manual_v1.pdf
│           ├── Panic_Basic_Receiver_Manual_v1.html
│           ├── Panic_Basic_Receiver_Manual_v1.pdf
│           ├── Panic_Basic_Sender_Manual_v1.html
│           └── Panic_Basic_Sender_Manual_v1.pdf
├── firmware/
│   ├── advanced/
│   │   ├── receiver-16x2/
│   │   │   └── Panic_adv_recv_final16x2/
│   │   │       ├── Panic_adv_recv_final16x2.ino
│   │   │       └── README.md
│   │   ├── receiver-20x4/
│   │   │   ├── Panic_adv_recv_20x4_STABLE/
│   │   │   │   ├── Panic_adv_recv_20x4_STABLE.ino
│   │   │   │   └── README.md
│   │   │   └── release/
│   │   │       ├── Panic_adv_recv_20x4_STABLE.ino.hex
│   │   │       └── Panic_adv_recv_20x4_STABLE.ino.with_bootloader.hex
│   │   ├── receiver-20x4-v2/
│   │   │   └── Panicadvrecev2LCD2/
│   │   │       ├── Panicadvrecev2LCD2.ino
│   │   │       └── README.md
│   │   └── sender/
│   │       ├── PanicsenderBasic_STABLE/
│   │       │   ├── PanicsenderBasic_STABLE.ino
│   │       │   └── README.md
│   │       └── release/
│   │           ├── PanicsenderBasic_STABLE.ino.hex
│   │           └── PanicsenderBasic_STABLE.ino.with_bootloader.hex
│   └── basic/
│       ├── receiver/
│       │   └── panicRecievBasic/
│       │       └── panicRecievBasic.ino
│       └── sender/
│           ├── PanicsenderBasic/
│           │   └── PanicsenderBasic.ino
│           └── release/
│               ├── PanicsenderBasic.ino.hex
│               └── PanicsenderBasic.ino.with_bootloader.hex
└── hardware/
    ├── Panic_Alarm_System_Circuit_Diagrams_v1.pdf
    ├── README.md
    └── circuit-diagrams/
        ├── advanced-receiver-16x2.pdf
        ├── advanced-receiver-16x2.svg
        ├── advanced-receiver-20x4-v2.pdf
        ├── advanced-receiver-20x4-v2.svg
        ├── advanced-receiver-20x4.pdf
        ├── advanced-receiver-20x4.svg
        ├── advanced-sender.pdf
        ├── advanced-sender.svg
        ├── basic-receiver.pdf
        ├── basic-receiver.svg
        ├── basic-sender.pdf
        └── basic-sender.svg
```
