# DMD32 (modified) - P10 driver for ESP32

Fork of Qudor-Engineer/DMD32 with double buffering, 6 MHz SPI and the row ghosting fix. Used by p10-clock-timer-esp32s3.

Infra DigiTech Private Limited

## Documentation

- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Library details:** [README.upstream.md](README.upstream.md), [CHANGES.txt](CHANGES.txt)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| DMD32 Library (Modified) for ESP32 | this folder | [PDF](docs/user-manual/units/DMD32_Library_Guide_v1.pdf) | [SVG](hardware/circuit-diagrams/dmd32-wiring.svg) / [PDF](hardware/circuit-diagrams/dmd32-wiring.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Origin and licence

Forked from https://github.com/Qudor-Engineer/DMD32 (itself a fork of Freetronics DMD). See [LICENSE](LICENSE).

## Repository layout

```
dmd32-esp32/
├── CHANGES.txt
├── DMD32.cpp
├── DMD32.h
├── LICENSE
├── README.md
├── README.upstream.md
├── connection.png
├── docs/
│   └── user-manual/
│       └── units/
│           ├── DMD32_Library_Guide_v1.html
│           └── DMD32_Library_Guide_v1.pdf
├── examples/
├── fonts/
├── hardware/
│   ├── DMD32_Circuit_Diagrams_v1.pdf
│   ├── README.md
│   └── circuit-diagrams/
│       ├── dmd32-wiring.pdf
│       └── dmd32-wiring.svg
├── keywords.txt
└── library.properties
```
