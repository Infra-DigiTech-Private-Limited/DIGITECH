# DMD32 (modified) - P10 driver for ESP32

Fork of Qudor-Engineer/DMD32 with double buffering, 6 MHz SPI and the row ghosting fix. Used by p10-clock-timer-esp32s3.

Infra DigiTech Private Limited

## Wiring

See [hardware/](hardware/README.md). Pins are set in `DMD32.h`.

## Origin and licence

Forked from https://github.com/Qudor-Engineer/DMD32 (itself a fork of Freetronics DMD). See [LICENSE](LICENSE), [CHANGES.txt](CHANGES.txt) and [README.upstream.md](README.upstream.md).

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
├── examples/
├── fonts/
├── hardware/
│   ├── DMD32_Circuit_Diagrams_v1.pdf
│   ├── README.md
│   └── circuit-diagrams/
│       └── dmd32-wiring.svg
├── keywords.txt
└── library.properties
```
