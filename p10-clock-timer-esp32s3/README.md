# P10 Clock & Timer Display (ESP32-S3, Wi-Fi)

Clock on the top row and countdown / count-up / date / scroll / days-left on the bottom row of 3 x 2 P10 panels. GPS, NTP and DS1307 time, phone setup over Wi-Fi.

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/P10_Clock_Timer_WiFi_Manual_v1.pdf](docs/user-manual/P10_Clock_Timer_WiFi_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/P10_Clock_Fixedd`](firmware/P10_Clock_Fixedd) | ESP32-S3 N16R8 | Current firmware v3.6.2 (Days Left auto countdown, Elegant font) |
| [`firmware/archive/v3.5.1/Clock_working`](firmware/archive/v3.5.1/Clock_working) | ESP32-S3 N16R8 | Previous firmware v3.5.1, kept for reference |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       └── P10_Clock_Timer_WiFi_Manual_v1.pdf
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
        └── clock-controller-esp32s3.svg
```
