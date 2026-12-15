# Rate Display Web Remote (IDB / Forex)

ESP8266 Wi-Fi keypad that sends rate updates to IDB (4-digit, 3 x 23) and Forex (5-digit, 1 x 10) rate boards.

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/Rate_Display_Web_Remote_Manual_v1.pdf](docs/user-manual/Rate_Display_Web_Remote_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/idb/IDB_Remote`](firmware/idb/IDB_Remote) | ESP8266 | IDB board remote |
| [`firmware/forex/Forex_remote`](firmware/forex/Forex_remote) | ESP8266 | Forex board remote (see known issue: stray `/`) |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       └── Rate_Display_Web_Remote_Manual_v1.pdf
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
        └── web-remote.svg
```
