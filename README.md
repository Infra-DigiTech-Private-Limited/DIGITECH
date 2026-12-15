# DIGITECH (restructured)

Infra DigiTech Private Limited firmware, split per product. Each top-level folder is planned to become its own repo.

| Folder | Product |
|---|---|
| `p10-clock-timer-esp32s3` | P10 Clock & Timer Display (ESP32-S3, Wi-Fi) |
| `p10-countdown-timer` | P10 Countdown Timer |
| `panic-alarm-system` | Wireless Panic Alarm System (LoRa) |
| `ncs-lora-7seg` | Wireless Nurse Call System (LoRa, 7-segment) |
| `call-bell-system` | Wireless Call Bell System (433 MHz RF) |
| `atmega8-calling-unit` | ATmega8 Calling Unit (NCS / QMS) + ESP8266 bridge |
| `gps-master-slave-clock` | GPS Master / Slave Clock System (LoRa) |
| `rate-display-web-remote` | Rate Display Web Remote (IDB / Forex) |
| `dmd32-esp32` | Modified DMD32 P10 library for ESP32 |
| `P10-gps-clock-display-existing-repo` | Manual for the existing P10-gps-clock-display repo |

Each product folder has `firmware/`, `hardware/` and `docs/`. **Every firmware unit (36 in total) has its own circuit diagram** in `hardware/circuit-diagrams/` (SVG + PDF) **and its own unit manual** in `docs/user-manual/units/` (PDF + HTML). Each product also keeps a system user manual in `docs/user-manual/`. The unit list with links is in each product's README.
See [MIGRATION.md](MIGRATION.md) for where every original file went.
