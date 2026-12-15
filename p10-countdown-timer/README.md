# P10 Countdown Timer (Days : Hrs : Min : Sec)

Wi-Fi countdown timer on P10 panels: ESP8266 web page sends commands to an Arduino UNO, DS3231 keeps it right through power cuts.

Infra DigiTech Private Limited

## Documentation

- **User manual:** [docs/user-manual/P10_Countdown_Timer_Manual_v1.pdf](docs/user-manual/P10_Countdown_Timer_Manual_v1.pdf) (HTML source alongside)
- **Circuit diagrams:** [hardware/](hardware/README.md)
- **Technical reference** (pins, protocols, settings, libraries): [docs/technical/](docs/technical/)

## Firmware

| Folder | Board | Role |
|---|---|---|
| [`firmware/esp8266-web/COUNTDOWN_ESP`](firmware/esp8266-web/COUNTDOWN_ESP) | ESP8266 | Wi-Fi hotspot and control page |
| [`firmware/uno-display-3x1/P10_COUNTDOWN`](firmware/uno-display-3x1/P10_COUNTDOWN) | Arduino UNO | Display for 3 x 1 panels |
| [`firmware/uno-display-3x2/3x2panel`](firmware/uno-display-3x2/3x2panel) | Arduino UNO | Display for 3 x 2 panels (large digits) |

Each sketch folder keeps its own README. Pre-compiled images, where available, are in a `release/` folder next to the sketch (`.hex` and `.with_bootloader.hex`).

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
│       └── P10_Countdown_Timer_Manual_v1.pdf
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
        └── countdown-uno-display.svg
```
