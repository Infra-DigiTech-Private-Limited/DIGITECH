# Rate Display Web Remote (IDB / Forex)

ESP8266 Wi-Fi keypad that sends rate updates to IDB (4-digit, 3 x 23) and Forex (5-digit, 1 x 10) rate boards.

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/Rate_Display_Web_Remote_Manual_v1.pdf](docs/user-manual/Rate_Display_Web_Remote_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| IDB Web Remote | [`firmware/idb`](firmware/idb) | [PDF](docs/user-manual/units/IDB_Web_Remote_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/idb-remote.svg) / [PDF](hardware/circuit-diagrams/idb-remote.pdf) |
| Forex Web Remote | [`firmware/forex`](firmware/forex) | [PDF](docs/user-manual/units/Forex_Web_Remote_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/forex-remote.svg) / [PDF](hardware/circuit-diagrams/forex-remote.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Known issues

- Forex_remote: delete the stray `/` line in `sendDigitsPacket()` before compiling.

## Repository layout

```
rate-display-web-remote/
├── README.md
├── docs/
│   ├── technical/
│   │   ├── forex-remote.md
│   │   └── idb-remote.md
│   └── user-manual/
│       ├── Rate_Display_Web_Remote_Manual_v1.html
│       ├── Rate_Display_Web_Remote_Manual_v1.pdf
│       └── units/
│           ├── Forex_Web_Remote_Manual_v1.html
│           ├── Forex_Web_Remote_Manual_v1.pdf
│           ├── IDB_Web_Remote_Manual_v1.html
│           └── IDB_Web_Remote_Manual_v1.pdf
├── firmware/
│   ├── forex/
│   │   └── Forex_remote/
│   │       ├── Forex_remote.ino
│   │       └── README.md
│   └── idb/
│       └── IDB_Remote/
│           ├── IDB_Remote.ino
│           └── README.md
└── hardware/
    ├── README.md
    ├── Rate_Display_Web_Remote_Circuit_Diagrams_v1.pdf
    └── circuit-diagrams/
        ├── forex-remote.pdf
        ├── forex-remote.svg
        ├── idb-remote.pdf
        └── idb-remote.svg
```
