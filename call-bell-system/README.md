# Wireless Call Bell System (433 MHz RF)

ESP32 controllers for 3-button EV1527 calling units, set up from a phone. Industrial (LEDs, buzzer, queue) and NCS serial-output models.

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/Wireless_Call_Bell_System_Manual_v1.pdf](docs/user-manual/Wireless_Call_Bell_System_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| Call Bell System: Industrial Controller | [`firmware/industrial`](firmware/industrial) | [PDF](docs/user-manual/units/Call_Bell_Industrial_Controller_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/industrial-controller.svg) / [PDF](hardware/circuit-diagrams/industrial-controller.pdf) |
| Call Bell System: NCS Serial Controller | [`firmware/ncs-serial`](firmware/ncs-serial) | [PDF](docs/user-manual/units/Call_Bell_NCS_Serial_Controller_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/ncs-serial-controller.svg) / [PDF](hardware/circuit-diagrams/ncs-serial-controller.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       ├── Wireless_Call_Bell_System_Manual_v1.pdf
│       └── units/
│           ├── Call_Bell_Industrial_Controller_Manual_v1.html
│           ├── Call_Bell_Industrial_Controller_Manual_v1.pdf
│           ├── Call_Bell_NCS_Serial_Controller_Manual_v1.html
│           └── Call_Bell_NCS_Serial_Controller_Manual_v1.pdf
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
        ├── industrial-controller.pdf
        ├── industrial-controller.svg
        ├── ncs-serial-controller.pdf
        └── ncs-serial-controller.svg
```
