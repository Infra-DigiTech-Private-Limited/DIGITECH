# Wireless Call Bell System (433 MHz RF)

ESP32 controllers for 3-button EV1527 calling units, set up from a phone. Industrial (LEDs, buzzer, queue) and NCS serial-output models.

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/Wireless_Call_Bell_System_Manual_v1.pdf](docs/user-manual/Wireless_Call_Bell_System_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/industrial/Call_Bell_System_Industrial`](firmware/industrial/Call_Bell_System_Industrial) | ESP32-S3 | Industrial controller, up to 12 units |
| [`firmware/ncs-serial/sketch_aug21a`](firmware/ncs-serial/sketch_aug21a) | ESP32 | RF-to-serial controller for displays, up to 100 units |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Repository layout

```
call-bell-system/
├── README.md
├── docs/
│   ├── technical/
│   │   ├── industrial.md
│   │   └── ncs-serial.md
│   └── user-manual/
│       ├── Wireless_Call_Bell_System_Manual_v1.html
│       └── Wireless_Call_Bell_System_Manual_v1.pdf
├── firmware/
│   ├── industrial/
│   │   └── Call_Bell_System_Industrial/
│   │       ├── Call_Bell_System_Industrial.ino
│   │       ├── README.md
│   │       └── data/
│   └── ncs-serial/
│       └── sketch_aug21a/
│           ├── sketch_aug21a.ino
│           └── data/
└── hardware/
    ├── README.md
    ├── Wireless_Call_Bell_System_Circuit_Diagrams_v1.pdf
    └── circuit-diagrams/
        ├── industrial-controller.svg
        └── ncs-serial-controller.svg
```
