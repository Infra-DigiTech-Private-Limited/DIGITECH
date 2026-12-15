# P10 Countdown Timer (Days : Hrs : Min : Sec)

Wi-Fi countdown timer on P10 panels: ESP8266 web page sends commands to an Arduino UNO, DS3231 keeps it right through power cuts.

Infra DigiTech Private Limited

## Documentation

- **System user manual:** [docs/user-manual/P10_Countdown_Timer_Manual_v1.pdf](docs/user-manual/P10_Countdown_Timer_Manual_v1.pdf)
- **Unit manuals and circuit diagrams:** one for every unit, in the table below
- **All circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Units

| Unit | Firmware | Unit manual | Circuit diagram |
|---|---|---|---|
| Countdown Timer: ESP8266 Web Module | [`firmware/esp8266-web`](firmware/esp8266-web) | [PDF](docs/user-manual/units/Countdown_ESP8266_Web_Module_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/countdown-esp8266-web.svg) / [PDF](hardware/circuit-diagrams/countdown-esp8266-web.pdf) |
| Countdown Timer: UNO Display (3 x 1 panels) | [`firmware/uno-display-3x1`](firmware/uno-display-3x1) | [PDF](docs/user-manual/units/Countdown_UNO_Display_3x1_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/countdown-uno-3x1.svg) / [PDF](hardware/circuit-diagrams/countdown-uno-3x1.pdf) |
| Countdown Timer: UNO Display (3 x 2 panels) | [`firmware/uno-display-3x2`](firmware/uno-display-3x2) | [PDF](docs/user-manual/units/Countdown_UNO_Display_3x2_Manual_v1.pdf) | [SVG](hardware/circuit-diagrams/countdown-uno-3x2.svg) / [PDF](hardware/circuit-diagrams/countdown-uno-3x2.pdf) |

Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

## Known issues

- Web page footer shows `Digitechclock` / `clock123`; the real hotspot is `DTTIMER02` / `12345678` (edit `PAGE_TAIL`).

## Repository layout

```
p10-countdown-timer/
├── README.md
├── docs/
│   ├── technical/
│   │   └── countdown-timer.md
│   └── user-manual/
│       ├── P10_Countdown_Timer_Manual_v1.html
│       ├── P10_Countdown_Timer_Manual_v1.pdf
│       └── units/
│           ├── Countdown_ESP8266_Web_Module_Manual_v1.html
│           ├── Countdown_ESP8266_Web_Module_Manual_v1.pdf
│           ├── Countdown_UNO_Display_3x1_Manual_v1.html
│           ├── Countdown_UNO_Display_3x1_Manual_v1.pdf
│           ├── Countdown_UNO_Display_3x2_Manual_v1.html
│           └── Countdown_UNO_Display_3x2_Manual_v1.pdf
├── firmware/
│   ├── esp8266-web/
│   │   └── COUNTDOWN_ESP/
│   │       └── COUNTDOWN_ESP.ino
│   ├── uno-display-3x1/
│   │   └── P10_COUNTDOWN/
│   │       └── P10_COUNTDOWN.ino
│   └── uno-display-3x2/
│       └── 3x2panel/
│           └── 3x2panel.ino
└── hardware/
    ├── P10_Countdown_Timer_Circuit_Diagrams_v1.pdf
    ├── README.md
    └── circuit-diagrams/
        ├── countdown-esp8266-web.pdf
        ├── countdown-esp8266-web.svg
        ├── countdown-uno-3x1.pdf
        ├── countdown-uno-3x1.svg
        ├── countdown-uno-3x2.pdf
        └── countdown-uno-3x2.svg
```
