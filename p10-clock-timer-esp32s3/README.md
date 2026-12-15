# P10 Clock & Timer Display (ESP32-S3, Wi-Fi)

Clock on the top row and countdown / count-up / date / scroll / days-left on the bottom row of 3 x 2 P10 panels. GPS, NTP and DS1307 time, phone setup over Wi-Fi.

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/P10_Clock_Timer_WiFi_Manual_v1.pdf](docs/user-manual/P10_Clock_Timer_WiFi_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| P10 Clock & Timer Controller v3.6.2 | [`firmware/P10_Clock_Fixedd`](firmware/P10_Clock_Fixedd) | [PDF](docs/user-manual/units/P10_Clock_Controller_v3.6.2_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/p10-clock-controller-v3.6.2.svg) / [PDF](hardware/circuit-diagrams/p10-clock-controller-v3.6.2.pdf) |
| P10 Clock & Timer Controller v3.5.1 | [`firmware/archive/v3.5.1/Clock_working`](firmware/archive/v3.5.1/Clock_working) | [PDF](docs/user-manual/units/P10_Clock_Controller_v3.5.1_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/p10-clock-controller-v3.5.1.svg) / [PDF](hardware/circuit-diagrams/p10-clock-controller-v3.5.1.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Repository layout

```
p10-clock-timer-esp32s3/
├── README.md
├── docs/
│   ├── technical/
│   │   ├── clock-working-v3.5.1.md
│   │   └── p10-clock-fixed-v3.6.2.md
│   └── user-manual/
│       ├── P10_Clock_Timer_WiFi_Manual_v1.html
│       ├── P10_Clock_Timer_WiFi_Manual_v1.pdf
│       └── units/
│           ├── P10_Clock_Controller_v3.5.1_Manual_v1.html
│           ├── P10_Clock_Controller_v3.5.1_Manual_v1.pdf
│           ├── P10_Clock_Controller_v3.6.2_Manual_v1.html
│           └── P10_Clock_Controller_v3.6.2_Manual_v1.pdf
├── firmware/
│   ├── P10_Clock_Fixedd/
│   │   ├── DMD32.cpp
│   │   ├── DMD32.h
│   │   ├── P10_Clock_Fixedd.ino
│   │   ├── README.md
│   │   ├── partitions.csv
│   │   ├── data/
│   │   └── fonts/
│   └── archive/
│       └── v3.5.1/
│           └── Clock_working/
│               ├── Clock_working.ino
│               ├── DMD32.cpp
│               ├── DMD32.h
│               ├── README.md
│               ├── partitions.csv
│               ├── data/
│               └── fonts/
└── hardware/
    ├── P10_Clock_Timer_WiFi_Circuit_Diagrams_v1.pdf
    ├── README.md
    └── circuit-diagrams/
        ├── p10-clock-controller-v3.5.1.pdf
        ├── p10-clock-controller-v3.5.1.svg
        ├── p10-clock-controller-v3.6.2.pdf
        └── p10-clock-controller-v3.6.2.svg
```
