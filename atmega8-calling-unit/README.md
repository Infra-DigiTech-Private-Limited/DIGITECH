# ATmega8 Calling Unit (NCS / QMS) + ESP8266 Wi-Fi Bridge

ATmega8 keypad calling units for the Nurse Call and Queue Management systems, with ESP8266 bridges to the MQTT server.

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/Calling_Unit_NCS_QMS_WiFi_Manual_v1.pdf](docs/user-manual/Calling_Unit_NCS_QMS_WiFi_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| QMS Calling Unit (ATmega8) | [`firmware/atmega8/qms`](firmware/atmega8/qms) | [PDF](docs/user-manual/units/QMS_Calling_Unit_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/qms-calling-unit.svg) / [PDF](hardware/circuit-diagrams/qms-calling-unit.pdf) |
| QMS Calling Unit, Lotus (ATmega8) | [`firmware/atmega8/qms-lotus`](firmware/atmega8/qms-lotus) | [PDF](docs/user-manual/units/QMS_Calling_Unit_Lotus_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/qms-lotus-calling-unit.svg) / [PDF](hardware/circuit-diagrams/qms-lotus-calling-unit.pdf) |
| NCS Calling Unit (ATmega8) | [`firmware/atmega8/ncs`](firmware/atmega8/ncs) | [PDF](docs/user-manual/units/NCS_Calling_Unit_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/ncs-calling-unit.svg) / [PDF](hardware/circuit-diagrams/ncs-calling-unit.pdf) |
| NCS Calling Unit, N-E-R reversed (ATmega8) | [`firmware/atmega8/ncs-reverse-NER`](firmware/atmega8/ncs-reverse-NER) | [PDF](docs/user-manual/units/NCS_Calling_Unit_NER_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/ncs-calling-unit-NER.svg) / [PDF](hardware/circuit-diagrams/ncs-calling-unit-NER.pdf) |
| NCS Wi-Fi Bridge (latest) | [`firmware/esp8266-bridge/ncs`](firmware/esp8266-bridge/ncs) | [PDF](docs/user-manual/units/NCS_WiFi_Bridge_Latest_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/ncs-bridge-latest.svg) / [PDF](hardware/circuit-diagrams/ncs-bridge-latest.pdf) |
| NCS Wi-Fi Bridge (Jan 2026, archive) | [`firmware/esp8266-bridge/ncs/archive/2026-01`](firmware/esp8266-bridge/ncs/archive/2026-01) | [PDF](docs/user-manual/units/NCS_WiFi_Bridge_2026-01_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/ncs-bridge-2026-01.svg) / [PDF](hardware/circuit-diagrams/ncs-bridge-2026-01.pdf) |
| NCS Wi-Fi Bridge (older, archive) | [`firmware/esp8266-bridge/ncs/archive/older`](firmware/esp8266-bridge/ncs/archive/older) | [PDF](docs/user-manual/units/NCS_WiFi_Bridge_Older_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/ncs-bridge-older.svg) / [PDF](hardware/circuit-diagrams/ncs-bridge-older.pdf) |
| QMS Wi-Fi Bridge | [`firmware/esp8266-bridge/qms`](firmware/esp8266-bridge/qms) | [PDF](docs/user-manual/units/QMS_WiFi_Bridge_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/qms-bridge.svg) / [PDF](hardware/circuit-diagrams/qms-bridge.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Known issues

- NCS ATmega8 firmware exists as .hex only; the source is not in the repo.
- Fuse high byte 0x59 disables RESET: chips need a parallel (HV) programmer such as TL866 with the 40-pin adapter.

## Repository layout

```
atmega8-calling-unit/
├── README.md
├── docs/
│   ├── programming/
│   │   └── tl866-fuse-settings.png
│   ├── technical/
│   │   └── atmega8-calling-units.md
│   └── user-manual/
│       ├── Calling_Unit_NCS_QMS_WiFi_Manual_v1.html
│       ├── Calling_Unit_NCS_QMS_WiFi_Manual_v1.pdf
│       └── units/
│           ├── NCS_Calling_Unit_Manual_v1.html
│           ├── NCS_Calling_Unit_Manual_v1.pdf
│           ├── NCS_Calling_Unit_NER_Manual_v1.html
│           ├── NCS_Calling_Unit_NER_Manual_v1.pdf
│           ├── NCS_WiFi_Bridge_2026-01_Manual_v1.html
│           ├── NCS_WiFi_Bridge_2026-01_Manual_v1.pdf
│           ├── NCS_WiFi_Bridge_Latest_Manual_v1.html
│           ├── NCS_WiFi_Bridge_Latest_Manual_v1.pdf
│           ├── NCS_WiFi_Bridge_Older_Manual_v1.html
│           ├── NCS_WiFi_Bridge_Older_Manual_v1.pdf
│           ├── QMS_Calling_Unit_Lotus_Manual_v1.html
│           ├── QMS_Calling_Unit_Lotus_Manual_v1.pdf
│           ├── QMS_Calling_Unit_Manual_v1.html
│           ├── QMS_Calling_Unit_Manual_v1.pdf
│           ├── QMS_WiFi_Bridge_Manual_v1.html
│           └── QMS_WiFi_Bridge_Manual_v1.pdf
├── firmware/
│   ├── atmega8/
│   │   ├── ncs/
│   │   │   └── MTTNCS.hex
│   │   ├── ncs-reverse-NER/
│   │   │   └── mttncs-N-R-E.hex
│   │   ├── qms/
│   │   │   ├── MTT.ASM
│   │   │   └── MTT.hex
│   │   └── qms-lotus/
│   │       ├── MTT-lotus.ASM
│   │       └── mtt-lotus.hex
│   └── esp8266-bridge/
│       ├── ncs/
│       │   ├── archive/
│       │   │   ├── 2026-01/
│       │   │   └── older/
│       │   └── ncs_new_esp_updated_cu/
│       │       └── ncs_new_esp_updated_cu.ino
│       └── qms/
│           └── wifi-keypad-transmitter-temp/
│               └── wifi-keypad-transmitter-temp.ino
└── hardware/
    ├── Calling_Unit_NCS_QMS_WiFi_Circuit_Diagrams_v1.pdf
    ├── README.md
    └── circuit-diagrams/
        ├── ncs-bridge-2026-01.pdf
        ├── ncs-bridge-2026-01.svg
        ├── ncs-bridge-latest.pdf
        ├── ncs-bridge-latest.svg
        ├── ncs-bridge-older.pdf
        ├── ncs-bridge-older.svg
        ├── ncs-calling-unit-NER.pdf
        ├── ncs-calling-unit-NER.svg
        ├── ncs-calling-unit.pdf
        ├── ncs-calling-unit.svg
        ├── qms-bridge.pdf
        ├── qms-bridge.svg
        ├── qms-calling-unit.pdf
        ├── qms-calling-unit.svg
        ├── qms-lotus-calling-unit.pdf
        └── qms-lotus-calling-unit.svg
```
