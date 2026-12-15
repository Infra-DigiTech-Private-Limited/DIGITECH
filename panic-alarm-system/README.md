# Wireless Panic Alarm System (LoRa)

Panic button senders and a staff-desk receiver over LoRa 433 MHz. Basic (old age home) and advanced (LCD, queue, heartbeat) editions.

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/Panic_Alarm_System_Manual_v1.pdf](docs/user-manual/Panic_Alarm_System_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/basic/sender/PanicsenderBasic`](firmware/basic/sender/PanicsenderBasic) | Arduino UNO | Basic sender |
| [`firmware/basic/receiver/panicRecievBasic`](firmware/basic/receiver/panicRecievBasic) | Arduino UNO | Basic receiver (see known issues) |
| [`firmware/advanced/sender/PanicsenderBasic_STABLE`](firmware/advanced/sender/PanicsenderBasic_STABLE) | Arduino UNO | Advanced sender with heartbeat |
| [`firmware/advanced/receiver-20x4/Panic_adv_recv_20x4_STABLE`](firmware/advanced/receiver-20x4/Panic_adv_recv_20x4_STABLE) | Arduino UNO | Receiver, 20x4 LCD, floor count + failure alerts |
| [`firmware/advanced/receiver-16x2/Panic_adv_recv_final16x2`](firmware/advanced/receiver-16x2/Panic_adv_recv_final16x2) | Arduino UNO | Receiver, 16x2 LCD |
| [`firmware/advanced/receiver-20x4-v2/Panicadvrecev2LCD2`](firmware/advanced/receiver-20x4-v2/Panicadvrecev2LCD2) | Arduino UNO | Receiver v2, 20x4 LCD, master reset + scrolling |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       └── Panic_Alarm_System_Manual_v1.pdf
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
        ├── advanced-receiver-lcd.svg
        ├── advanced-sender.svg
        ├── basic-receiver.svg
        └── basic-sender.svg
```
