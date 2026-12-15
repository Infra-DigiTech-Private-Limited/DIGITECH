# ATmega8 Calling Unit (NCS / QMS) + ESP8266 Wi-Fi Bridge

ATmega8 keypad calling units for the Nurse Call and Queue Management systems, with ESP8266 bridges to the MQTT server.

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/Calling_Unit_NCS_QMS_WiFi_Manual_v1.pdf](docs/user-manual/Calling_Unit_NCS_QMS_WiFi_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/atmega8/qms`](firmware/atmega8/qms) | ATmega8 | QMS calling unit: MTT.ASM + MTT.hex |
| [`firmware/atmega8/qms-lotus`](firmware/atmega8/qms-lotus) | ATmega8 | Lotus variant: MTT-lotus.ASM + hex |
| [`firmware/atmega8/ncs`](firmware/atmega8/ncs) | ATmega8 | NCS calling unit (hex only, no source) |
| [`firmware/atmega8/ncs-reverse-NER`](firmware/atmega8/ncs-reverse-NER) | ATmega8 | NCS, reversed signals, N/E/R buttons (hex only) |
| [`firmware/esp8266-bridge/ncs/ncs_new_esp_updated_cu`](firmware/esp8266-bridge/ncs/ncs_new_esp_updated_cu) | ESP8266 | Latest NCS bridge (repeat filtering) |
| [`firmware/esp8266-bridge/ncs/archive/`](firmware/esp8266-bridge/ncs/archive/) | ESP8266 | Older NCS bridges (2026-01 and older) |
| [`firmware/esp8266-bridge/qms/wifi-keypad-transmitter-temp`](firmware/esp8266-bridge/qms/wifi-keypad-transmitter-temp) | ESP8266 | QMS bridge |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       └── Calling_Unit_NCS_QMS_WiFi_Manual_v1.pdf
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
        └── calling-unit-wifi-bridge.svg
```
