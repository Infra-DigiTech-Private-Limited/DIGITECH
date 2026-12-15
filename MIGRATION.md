# DIGITECH monorepo split: review before moving

Source: `Infra-DigiTech-Private-Limited/DIGITECH` (commit 9be0b42). Every one of its 161 files is listed below, either with its new place or the reason it was left out.

## Proposed repos

| Folder (= repo name) | Product |
|---|---|
| `p10-clock-timer-esp32s3` | P10 Clock & Timer Display (ESP32-S3, Wi-Fi) |
| `p10-countdown-timer` | P10 Countdown Timer (Days : Hrs : Min : Sec) |
| `panic-alarm-system` | Wireless Panic Alarm System (LoRa) |
| `ncs-lora-7seg` | Wireless Nurse Call System (LoRa, 7-Segment) |
| `call-bell-system` | Wireless Call Bell System (433 MHz RF) |
| `atmega8-calling-unit` | ATmega8 Calling Unit (NCS / QMS) + ESP8266 Wi-Fi Bridge |
| `gps-master-slave-clock` | GPS Master / Slave Clock System (LoRa) |
| `rate-display-web-remote` | Rate Display Web Remote (IDB / Forex) |
| `dmd32-esp32` | DMD32 (modified) - P10 driver for ESP32 |
| `P10-gps-clock-display-existing-repo` | Your uploaded AM/PM GPS clock manual, for the existing `P10-gps-clock-display` repo |

## What was added (new)

- `README.md` per repo: overview, firmware table, known issues, layout tree
- `docs/user-manual/*.pdf` (+ `.html` source): end-user manual in the style of the P10 GPS Clock manual
- `hardware/circuit-diagrams/*.svg` + `hardware/*_Circuit_Diagrams_v1.pdf`: wiring diagram per unit, from the firmware pin definitions
- `docs/technical/*.md`: the original READMEs (pins, protocols, settings, libraries)
- `.gitignore` per repo (ignores Arduino `build/` output)

## Firmware was not edited

No `.ino`, `.cpp`, `.h`, `.ASM`, `.hex` or web file was changed. Sketch folders keep their names so the Arduino IDE still opens them. Pre-compiled `.hex` files moved from `build/arduino.avr.uno/` to a `release/` folder beside the sketch.

## Things to check

- Diagrams marked `*` (module supply voltage) and the ATmega8 port use (read from `MTT.ASM`) need checking against the PCB.
- Relative links inside the original READMEs (now in `docs/technical/` and in each sketch folder) still point at the old folder names.
- Wi-Fi names and passwords are written into several sketches and the manuals; if these repos will be public, change them first.

## File map (old path -> new path)

| Old path | New path |
|---|---|
| `Advance Panic alarm system/Panic_adv_recv_20x4_STABLE/Panic_adv_recv_20x4_STABLE.ino` | `panic-alarm-system/firmware/advanced/receiver-20x4/Panic_adv_recv_20x4_STABLE/Panic_adv_recv_20x4_STABLE.ino` |
| `Advance Panic alarm system/Panic_adv_recv_20x4_STABLE/README.md` | `panic-alarm-system/firmware/advanced/receiver-20x4/Panic_adv_recv_20x4_STABLE/README.md` |
| `Advance Panic alarm system/Panic_adv_recv_20x4_STABLE/build/arduino.avr.uno/Panic_adv_recv_20x4_STABLE.ino.hex` | `panic-alarm-system/firmware/advanced/receiver-20x4/release/Panic_adv_recv_20x4_STABLE.ino.hex` |
| `Advance Panic alarm system/Panic_adv_recv_20x4_STABLE/build/arduino.avr.uno/Panic_adv_recv_20x4_STABLE.ino.with_bootloader.hex` | `panic-alarm-system/firmware/advanced/receiver-20x4/release/Panic_adv_recv_20x4_STABLE.ino.with_bootloader.hex` |
| `Advance Panic alarm system/Panic_adv_recv_final16x2/Panic_adv_recv_final16x2.ino` | `panic-alarm-system/firmware/advanced/receiver-16x2/Panic_adv_recv_final16x2/Panic_adv_recv_final16x2.ino` |
| `Advance Panic alarm system/Panic_adv_recv_final16x2/README.md` | `panic-alarm-system/firmware/advanced/receiver-16x2/Panic_adv_recv_final16x2/README.md` |
| `Advance Panic alarm system/PanicsenderBasic_STABLE/PanicsenderBasic_STABLE.ino` | `panic-alarm-system/firmware/advanced/sender/PanicsenderBasic_STABLE/PanicsenderBasic_STABLE.ino` |
| `Advance Panic alarm system/PanicsenderBasic_STABLE/README.md` | `panic-alarm-system/firmware/advanced/sender/PanicsenderBasic_STABLE/README.md` |
| `Advance Panic alarm system/PanicsenderBasic_STABLE/build/arduino.avr.uno/PanicsenderBasic_STABLE.ino.hex` | `panic-alarm-system/firmware/advanced/sender/release/PanicsenderBasic_STABLE.ino.hex` |
| `Advance Panic alarm system/PanicsenderBasic_STABLE/build/arduino.avr.uno/PanicsenderBasic_STABLE.ino.with_bootloader.hex` | `panic-alarm-system/firmware/advanced/sender/release/PanicsenderBasic_STABLE.ino.with_bootloader.hex` |
| `Advance Panic alarm system/README.md` | `panic-alarm-system/docs/technical/advanced-system.md` |
| `Atemga 8_cu_ncs_qms/NCS -Atmega 8 calling unit/MTTNCS HK PTY/new MTTNCS reverse sig/mttncs with N-E-R/mttncs-N-R-E.hex` | `atmega8-calling-unit/firmware/atmega8/ncs-reverse-NER/mttncs-N-R-E.hex` |
| `Atemga 8_cu_ncs_qms/NCS -Atmega 8 calling unit/MTTNCS.hex` | `atmega8-calling-unit/firmware/atmega8/ncs/MTTNCS.hex` |
| `Atemga 8_cu_ncs_qms/NCS -Atmega 8 calling unit/ncs_new_esp_updated_cu/ncs_new_esp_updated_cu.ino` | `atmega8-calling-unit/firmware/esp8266-bridge/ncs/ncs_new_esp_updated_cu/ncs_new_esp_updated_cu.ino` |
| `Atemga 8_cu_ncs_qms/NCS -Atmega 8 calling unit/nurse ESP/nurse_digitech ( Atmega8)/nurse_digitech 2400/nurse_digitech/nurse_digitech.ino` | `atmega8-calling-unit/firmware/esp8266-bridge/ncs/archive/older/nurse_digitech/nurse_digitech.ino` |
| `Atemga 8_cu_ncs_qms/NCS -Atmega 8 calling unit/nurse esp new ph 27_1_26/nurse ESP/nurse_digitech ( Atmega8)/nurse_digitech 2400/nurse_digitech/nurse_digitech.ino` | `atmega8-calling-unit/firmware/esp8266-bridge/ncs/archive/2026-01/nurse_digitech/nurse_digitech.ino` |
| `Atemga 8_cu_ncs_qms/QMS Atmega 8 calling unit/Atmega 8 calling unit program new 0000/atmega8 calling unit ic program settings.png` | `atmega8-calling-unit/docs/programming/tl866-fuse-settings.png` |
| `Atemga 8_cu_ncs_qms/QMS Atmega 8 calling unit/Atmega 8 calling unit program new 0000/mtt files/MTT.ASM` | `atmega8-calling-unit/firmware/atmega8/qms/MTT.ASM` |
| `Atemga 8_cu_ncs_qms/QMS Atmega 8 calling unit/Atmega 8 calling unit program new 0000/mtt files/MTT.hex` | `atmega8-calling-unit/firmware/atmega8/qms/MTT.hex` |
| `Atemga 8_cu_ncs_qms/QMS Atmega 8 calling unit/ESP for Atmega8 CU/wifi-keypad-transmitter-temp (Atmega8)/wifi-keypad-transmitter-temp/wifi-keypad-transmitter-temp.ino` | `atmega8-calling-unit/firmware/esp8266-bridge/qms/wifi-keypad-transmitter-temp/wifi-keypad-transmitter-temp.ino` |
| `Atemga 8_cu_ncs_qms/README.md` | `atmega8-calling-unit/docs/technical/atmega8-calling-units.md` |
| `Atemga 8_cu_ncs_qms/lotus/MTT-lotus.ASM` | `atmega8-calling-unit/firmware/atmega8/qms-lotus/MTT-lotus.ASM` |
| `Atemga 8_cu_ncs_qms/lotus/mtt-lotus.hex` | `atmega8-calling-unit/firmware/atmega8/qms-lotus/mtt-lotus.hex` |
| `Basic  panic alaram system(old age home)/PanicsenderBasic/PanicsenderBasic.ino` | `panic-alarm-system/firmware/basic/sender/PanicsenderBasic/PanicsenderBasic.ino` |
| `Basic  panic alaram system(old age home)/PanicsenderBasic/build/arduino.avr.uno/PanicsenderBasic.ino.hex` | `panic-alarm-system/firmware/basic/sender/release/PanicsenderBasic.ino.hex` |
| `Basic  panic alaram system(old age home)/PanicsenderBasic/build/arduino.avr.uno/PanicsenderBasic.ino.with_bootloader.hex` | `panic-alarm-system/firmware/basic/sender/release/PanicsenderBasic.ino.with_bootloader.hex` |
| `Basic  panic alaram system(old age home)/README.md` | `panic-alarm-system/docs/technical/basic-system.md` |
| `Basic  panic alaram system(old age home)/panicRecievBasic/panicRecievBasic.ino` | `panic-alarm-system/firmware/basic/receiver/panicRecievBasic/panicRecievBasic.ino` |
| `Call_Bell_System_Industrial/Call_Bell_System_Industrial.ino` | `call-bell-system/firmware/industrial/Call_Bell_System_Industrial/Call_Bell_System_Industrial.ino` |
| `Call_Bell_System_Industrial/README.md` | `call-bell-system/firmware/industrial/Call_Bell_System_Industrial/README.md` |
| `Call_Bell_System_Industrial/data/index.html` | `call-bell-system/firmware/industrial/Call_Bell_System_Industrial/data/index.html` |
| `Call_Bell_System_Industrial/data/logo.png` | `call-bell-system/firmware/industrial/Call_Bell_System_Industrial/data/logo.png` |
| `Call_Bell_System_NCS_Sev/README.md` | `call-bell-system/docs/technical/ncs-serial.md` |
| `Call_Bell_System_NCS_Sev/sketch_aug21a/data/index.html` | `call-bell-system/firmware/ncs-serial/sketch_aug21a/data/index.html` |
| `Call_Bell_System_NCS_Sev/sketch_aug21a/data/logo.png` | `call-bell-system/firmware/ncs-serial/sketch_aug21a/data/logo.png` |
| `Call_Bell_System_NCS_Sev/sketch_aug21a/sketch_aug21a.ino` | `call-bell-system/firmware/ncs-serial/sketch_aug21a/sketch_aug21a.ino` |
| `Clock_working/Clock_working.ino` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/Clock_working.ino` |
| `Clock_working/DMD32.cpp` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/DMD32.cpp` |
| `Clock_working/DMD32.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/DMD32.h` |
| `Clock_working/README.md` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/README.md` |
| `Clock_working/data/control.html` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/data/control.html` |
| `Clock_working/data/settings.html` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/data/settings.html` |
| `Clock_working/fonts/Arial14.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Arial14.h` |
| `Clock_working/fonts/Arial_38b.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Arial_38b.h` |
| `Clock_working/fonts/Arial_Black21.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Arial_Black21.h` |
| `Clock_working/fonts/Arial_Black_16_ISO_8859_1.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Arial_Black_16_ISO_8859_1.h` |
| `Clock_working/fonts/Arial_black_16.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Arial_black_16.h` |
| `Clock_working/fonts/BodoniMTBlack24.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/BodoniMTBlack24.h` |
| `Clock_working/fonts/Comic24.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Comic24.h` |
| `Clock_working/fonts/Droid_Sans_24.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Droid_Sans_24.h` |
| `Clock_working/fonts/SystemFont5x7.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/SystemFont5x7.h` |
| `Clock_working/fonts/Tahoma_32.h` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/fonts/Tahoma_32.h` |
| `Clock_working/partitions.csv` | `p10-clock-timer-esp32s3/firmware/archive/v3.5.1/Clock_working/partitions.csv` |
| `Countdown 3 panel days_hours_min_sec(with documentation)/3x2panel/3x2panel.ino` | `p10-countdown-timer/firmware/uno-display-3x2/3x2panel/3x2panel.ino` |
| `Countdown 3 panel days_hours_min_sec(with documentation)/COUNTDOWN_ESP/COUNTDOWN_ESP.ino` | `p10-countdown-timer/firmware/esp8266-web/COUNTDOWN_ESP/COUNTDOWN_ESP.ino` |
| `Countdown 3 panel days_hours_min_sec(with documentation)/P10_COUNTDOWN/P10_COUNTDOWN.ino` | `p10-countdown-timer/firmware/uno-display-3x1/P10_COUNTDOWN/P10_COUNTDOWN.ino` |
| `Countdown 3 panel days_hours_min_sec(with documentation)/README.md` | `p10-countdown-timer/docs/technical/countdown-timer.md` |
| `DMD32/CHANGES.txt` | `dmd32-esp32/CHANGES.txt` |
| `DMD32/DMD32.cpp` | `dmd32-esp32/DMD32.cpp` |
| `DMD32/DMD32.h` | `dmd32-esp32/DMD32.h` |
| `DMD32/LICENSE` | `dmd32-esp32/LICENSE` |
| `DMD32/README.md` | `dmd32-esp32/README.md` |
| `DMD32/connection.png` | `dmd32-esp32/connection.png` |
| `DMD32/examples/dmd_clock_readout/dmd_clock_readout.ino` | `dmd32-esp32/examples/dmd_clock_readout/dmd_clock_readout.ino` |
| `DMD32/examples/dmd_demo/dmd_demo.ino` | `dmd32-esp32/examples/dmd_demo/dmd_demo.ino` |
| `DMD32/examples/dmd_latin_chars/dmd_latin_chars.ino` | `dmd32-esp32/examples/dmd_latin_chars/dmd_latin_chars.ino` |
| `DMD32/fonts/Arial14.h` | `dmd32-esp32/fonts/Arial14.h` |
| `DMD32/fonts/Arial_38b.h` | `dmd32-esp32/fonts/Arial_38b.h` |
| `DMD32/fonts/Arial_Black21.h` | `dmd32-esp32/fonts/Arial_Black21.h` |
| `DMD32/fonts/Arial_Black_16_ISO_8859_1.h` | `dmd32-esp32/fonts/Arial_Black_16_ISO_8859_1.h` |
| `DMD32/fonts/Arial_black_16.h` | `dmd32-esp32/fonts/Arial_black_16.h` |
| `DMD32/fonts/BodoniMTBlack24.h` | `dmd32-esp32/fonts/BodoniMTBlack24.h` |
| `DMD32/fonts/Comic24.h` | `dmd32-esp32/fonts/Comic24.h` |
| `DMD32/fonts/Droid_Sans_24.h` | `dmd32-esp32/fonts/Droid_Sans_24.h` |
| `DMD32/fonts/SystemFont5x7.h` | `dmd32-esp32/fonts/SystemFont5x7.h` |
| `DMD32/fonts/Tahoma_32.h` | `dmd32-esp32/fonts/Tahoma_32.h` |
| `DMD32/keywords.txt` | `dmd32-esp32/keywords.txt` |
| `DMD32/library.properties` | `dmd32-esp32/library.properties` |
| `Forex_remote/Forex_remote.ino` | `rate-display-web-remote/firmware/forex/Forex_remote/Forex_remote.ino` |
| `Forex_remote/README.md` | `rate-display-web-remote/firmware/forex/Forex_remote/README.md` |
| `IDB_Remote/IDB_Remote.ino` | `rate-display-web-remote/firmware/idb/IDB_Remote/IDB_Remote.ino` |
| `IDB_Remote/README.md` | `rate-display-web-remote/firmware/idb/IDB_Remote/README.md` |
| `LoraClock/README.md` | `gps-master-slave-clock/docs/technical/basic-relay-sim28.md` |
| `LoraClock/new gps sim28 TRANSMITTER/GPS_UPDATED/GPS_UPDATED.ino` | `gps-master-slave-clock/firmware/basic-relay-sim28/transmitter/GPS_UPDATED/GPS_UPDATED.ino` |
| `LoraClock/new gps sim28 TRANSMITTER/GPS_UPDATED/build/arduino.avr.uno/GPS_UPDATED.ino.hex` | `gps-master-slave-clock/firmware/basic-relay-sim28/transmitter/release/GPS_UPDATED.ino.hex` |
| `LoraClock/new gps sim28 TRANSMITTER/GPS_UPDATED/build/arduino.avr.uno/GPS_UPDATED.ino.with_bootloader.hex` | `gps-master-slave-clock/firmware/basic-relay-sim28/transmitter/release/GPS_UPDATED.ino.with_bootloader.hex` |
| `LoraClock/new sim28 gps RECEIVER/clock_slave_updated/build/arduino.avr.uno/clock_slave_updated.ino.hex` | `gps-master-slave-clock/firmware/basic-relay-sim28/receiver/release/clock_slave_updated.ino.hex` |
| `LoraClock/new sim28 gps RECEIVER/clock_slave_updated/build/arduino.avr.uno/clock_slave_updated.ino.with_bootloader.hex` | `gps-master-slave-clock/firmware/basic-relay-sim28/receiver/release/clock_slave_updated.ino.with_bootloader.hex` |
| `LoraClock/new sim28 gps RECEIVER/clock_slave_updated/clock_slave_updated.ino` | `gps-master-slave-clock/firmware/basic-relay-sim28/receiver/clock_slave_updated/clock_slave_updated.ino` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/GPS_E22_TX_UPDT/GPS_E22_TX_UPDT.ino` | `gps-master-slave-clock/firmware/high-range-e22/master-uno/GPS_E22_TX_UPDT/GPS_E22_TX_UPDT.ino` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/GPS_E22_TX_UPDT/build/arduino.avr.uno/GPS_E22_TX_UPDT.ino.hex` | `gps-master-slave-clock/firmware/high-range-e22/master-uno/release/GPS_E22_TX_UPDT.ino.hex` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/GPS_E22_TX_UPDT/build/arduino.avr.uno/GPS_E22_TX_UPDT.ino.with_bootloader.hex` | `gps-master-slave-clock/firmware/high-range-e22/master-uno/release/GPS_E22_TX_UPDT.ino.with_bootloader.hex` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rece_tft/build/arduino.avr.uno/rece_tft.ino.hex` | `gps-master-slave-clock/firmware/high-range-e22/status-tft-uno/release/rece_tft.ino.hex` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rece_tft/build/arduino.avr.uno/rece_tft.ino.with_bootloader.hex` | `gps-master-slave-clock/firmware/high-range-e22/status-tft-uno/release/rece_tft.ino.with_bootloader.hex` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rece_tft/rece_tft.ino` | `gps-master-slave-clock/firmware/high-range-e22/status-tft-uno/rece_tft/rece_tft.ino` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rx_udt/build/arduino.avr.uno/rx_udt.ino.hex` | `gps-master-slave-clock/firmware/high-range-e22/clock-receiver/release/rx_udt.ino.hex` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rx_udt/build/arduino.avr.uno/rx_udt.ino.with_bootloader.hex` | `gps-master-slave-clock/firmware/high-range-e22/clock-receiver/release/rx_udt.ino.with_bootloader.hex` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rx_udt/rx_udt.ino` | `gps-master-slave-clock/firmware/high-range-e22/clock-receiver/rx_udt/rx_udt.ino` |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/tft using stm32/stm32masterprogram/stm32masterprogram.ino` | `gps-master-slave-clock/firmware/high-range-e22/status-tft-stm32/stm32masterprogram/stm32masterprogram.ino` |
| `Master_Slave_Clock_Low-High-Range12-11-26/README.md` | `gps-master-slave-clock/docs/technical/master-slave-low-high-range.md` |
| `Master_Slave_Clock_Low-High-Range12-11-26/master and slave gps-sim22-loraRA02/Booster/BOOSTER_SYNC/BOOSTER_SYNC.ino` | `gps-master-slave-clock/firmware/low-range-ra02/booster/BOOSTER_SYNC/BOOSTER_SYNC.ino` |
| `Master_Slave_Clock_Low-High-Range12-11-26/master and slave gps-sim22-loraRA02/Lora-RA02-328-Receiver_for display/CLOCK_RX_SYNC/CLOCK_RX_SYNC.ino` | `gps-master-slave-clock/firmware/low-range-ra02/clock-receiver/CLOCK_RX_SYNC/CLOCK_RX_SYNC.ino` |
| `Master_Slave_Clock_Low-High-Range12-11-26/master and slave gps-sim22-loraRA02/stm for master lora and tft/MASTER_SYNC/MASTER_SYNC.ino` | `gps-master-slave-clock/firmware/low-range-ra02/master-stm32/MASTER_SYNC/MASTER_SYNC.ino` |
| `NCS(7 SEG)/CODE.txt` | `ncs-lora-7seg/docs/code-tables/CODE.txt` |
| `NCS(7 SEG)/LoraNCSrecv_reliable/LoraNCSrecv_reliable.ino` | `ncs-lora-7seg/firmware/receiver/LoraNCSrecv_reliable/LoraNCSrecv_reliable.ino` |
| `NCS(7 SEG)/LoraNCSrecv_reliable/build/arduino.avr.uno/LoraNCSrecv_reliable.ino.hex` | `ncs-lora-7seg/firmware/receiver/release/LoraNCSrecv_reliable.ino.hex` |
| `NCS(7 SEG)/LoraNCSrecv_reliable/build/arduino.avr.uno/LoraNCSrecv_reliable.ino.with_bootloader.hex` | `ncs-lora-7seg/firmware/receiver/release/LoraNCSrecv_reliable.ino.with_bootloader.hex` |
| `NCS(7 SEG)/LoraNCStrans_hybrid_power_battery/LoraNCStrans_hybrid_power_battery.ino` | `ncs-lora-7seg/firmware/transmitter/LoraNCStrans_hybrid_power_battery/LoraNCStrans_hybrid_power_battery.ino` |
| `NCS(7 SEG)/README.md` | `ncs-lora-7seg/docs/technical/lora-ncs.md` |
| `NCS(7 SEG)/rearranged_256_button_codes.txt` | `ncs-lora-7seg/docs/code-tables/rearranged_256_button_codes.txt` |
| `P10_Clock_Fixedd/DMD32.cpp` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/DMD32.cpp` |
| `P10_Clock_Fixedd/DMD32.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/DMD32.h` |
| `P10_Clock_Fixedd/P10_Clock_Fixedd.ino` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/P10_Clock_Fixedd.ino` |
| `P10_Clock_Fixedd/README.md` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/README.md` |
| `P10_Clock_Fixedd/data/control.html` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/data/control.html` |
| `P10_Clock_Fixedd/data/settings.html` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/data/settings.html` |
| `P10_Clock_Fixedd/fonts/Arial14.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Arial14.h` |
| `P10_Clock_Fixedd/fonts/Arial_38b.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Arial_38b.h` |
| `P10_Clock_Fixedd/fonts/Arial_Black21.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Arial_Black21.h` |
| `P10_Clock_Fixedd/fonts/Arial_Black_16_ISO_8859_1.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Arial_Black_16_ISO_8859_1.h` |
| `P10_Clock_Fixedd/fonts/Arial_black_16.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Arial_black_16.h` |
| `P10_Clock_Fixedd/fonts/BodoniMTBlack24.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/BodoniMTBlack24.h` |
| `P10_Clock_Fixedd/fonts/Comic24.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Comic24.h` |
| `P10_Clock_Fixedd/fonts/Droid_Sans_24.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Droid_Sans_24.h` |
| `P10_Clock_Fixedd/fonts/SystemFont5x7.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/SystemFont5x7.h` |
| `P10_Clock_Fixedd/fonts/Tahoma_32.h` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/fonts/Tahoma_32.h` |
| `P10_Clock_Fixedd/partitions.csv` | `p10-clock-timer-esp32s3/firmware/P10_Clock_Fixedd/partitions.csv` |
| `Panicadvrecev2LCD2/Panicadvrecev2LCD2.ino` | `panic-alarm-system/firmware/advanced/receiver-20x4-v2/Panicadvrecev2LCD2/Panicadvrecev2LCD2.ino` |
| `Panicadvrecev2LCD2/README.md` | `panic-alarm-system/firmware/advanced/receiver-20x4-v2/Panicadvrecev2LCD2/README.md` |
| `power/README.md` | `ncs-lora-7seg/firmware/experimental/node-gateway-ack/power/README.md` |
| `power/power.ino` | `ncs-lora-7seg/firmware/experimental/node-gateway-ack/power/power.ino` |
| `P10_Clock_Fixedd/README.md` (copy) | `p10-clock-timer-esp32s3/docs/technical/p10-clock-fixed-v3.6.2.md` |
| `Clock_working/README.md` (copy) | `p10-clock-timer-esp32s3/docs/technical/clock-working-v3.5.1.md` |
| `Countdown 3 panel days_hours_min_sec(with documentation)/README.md` (copy) | `p10-countdown-timer/docs/technical/countdown-timer.md` |
| `Panicadvrecev2LCD2/README.md` (copy) | `panic-alarm-system/docs/technical/receiver-20x4-v2.md` |
| `power/README.md` (copy) | `ncs-lora-7seg/docs/technical/node-gateway-ack.md` |
| `Call_Bell_System_Industrial/README.md` (copy) | `call-bell-system/docs/technical/industrial.md` |
| `Atemga 8_cu_ncs_qms/README.md` (copy) | `atmega8-calling-unit/docs/technical/atmega8-calling-units.md` |
| `IDB_Remote/README.md` (copy) | `rate-display-web-remote/docs/technical/idb-remote.md` |
| `Forex_remote/README.md` (copy) | `rate-display-web-remote/docs/technical/forex-remote.md` |

## Left out

| Old path | Reason |
|---|---|
| `Advance Panic alarm system/Panic_adv_recv_20x4_STABLE/build/arduino.avr.uno/Panic_adv_recv_20x4_STABLE.ino.eep` | compiler intermediate (empty EEPROM image) |
| `Advance Panic alarm system/Panic_adv_recv_20x4_STABLE/build/arduino.avr.uno/Panic_adv_recv_20x4_STABLE.ino.elf` | compiler intermediate; rebuilt from source |
| `Advance Panic alarm system/Panic_adv_recv_20x4_STABLE/build/arduino.avr.uno/Panic_adv_recv_20x4_STABLE.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `Advance Panic alarm system/PanicsenderBasic_STABLE/build/arduino.avr.uno/PanicsenderBasic_STABLE.ino.eep` | compiler intermediate (empty EEPROM image) |
| `Advance Panic alarm system/PanicsenderBasic_STABLE/build/arduino.avr.uno/PanicsenderBasic_STABLE.ino.elf` | compiler intermediate; rebuilt from source |
| `Advance Panic alarm system/PanicsenderBasic_STABLE/build/arduino.avr.uno/PanicsenderBasic_STABLE.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `Atemga 8_cu_ncs_qms/NCS -Atmega 8 calling unit/atmega8 calling unit ic program settings.png` | byte-identical duplicate of the QMS copy |
| `Atemga 8_cu_ncs_qms/README.md` | moved to docs/technical (DOC_COPIES) |
| `Basic  panic alaram system(old age home)/PanicsenderBasic/build/arduino.avr.uno/PanicsenderBasic.ino.eep` | compiler intermediate (empty EEPROM image) |
| `Basic  panic alaram system(old age home)/PanicsenderBasic/build/arduino.avr.uno/PanicsenderBasic.ino.elf` | compiler intermediate; rebuilt from source |
| `Basic  panic alaram system(old age home)/PanicsenderBasic/build/arduino.avr.uno/PanicsenderBasic.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `Call_Bell_System_NCS_Sev/data/index.html` | byte-identical duplicate of sketch_aug21a/data/ |
| `Call_Bell_System_NCS_Sev/data/logo.png` | byte-identical duplicate of sketch_aug21a/data/ |
| `Countdown 3 panel days_hours_min_sec(with documentation)/README.md` | moved to docs/technical (DOC_COPIES) |
| `LoraClock/new gps sim28 TRANSMITTER/GPS_UPDATED/build/arduino.avr.uno/GPS_UPDATED.ino.eep` | compiler intermediate (empty EEPROM image) |
| `LoraClock/new gps sim28 TRANSMITTER/GPS_UPDATED/build/arduino.avr.uno/GPS_UPDATED.ino.elf` | compiler intermediate; rebuilt from source |
| `LoraClock/new gps sim28 TRANSMITTER/GPS_UPDATED/build/arduino.avr.uno/GPS_UPDATED.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `LoraClock/new sim28 gps RECEIVER/clock_slave_updated/build/arduino.avr.uno/clock_slave_updated.ino.eep` | compiler intermediate (empty EEPROM image) |
| `LoraClock/new sim28 gps RECEIVER/clock_slave_updated/build/arduino.avr.uno/clock_slave_updated.ino.elf` | compiler intermediate; rebuilt from source |
| `LoraClock/new sim28 gps RECEIVER/clock_slave_updated/build/arduino.avr.uno/clock_slave_updated.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/GPS_E22_TX_UPDT/build/arduino.avr.uno/GPS_E22_TX_UPDT.ino.eep` | compiler intermediate (empty EEPROM image) |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/GPS_E22_TX_UPDT/build/arduino.avr.uno/GPS_E22_TX_UPDT.ino.elf` | compiler intermediate; rebuilt from source |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/GPS_E22_TX_UPDT/build/arduino.avr.uno/GPS_E22_TX_UPDT.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rece_tft/build/arduino.avr.uno/rece_tft.ino.eep` | compiler intermediate (empty EEPROM image) |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rece_tft/build/arduino.avr.uno/rece_tft.ino.elf` | compiler intermediate; rebuilt from source |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rece_tft/build/arduino.avr.uno/rece_tft.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rx_udt/build/arduino.avr.uno/rx_udt.ino.eep` | compiler intermediate (empty EEPROM image) |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rx_udt/build/arduino.avr.uno/rx_udt.ino.elf` | compiler intermediate; rebuilt from source |
| `Master_Slave_Clock_Low-High-Range12-11-26/Master_slave_clk_gpsNEOM9N_LoraE22/rx_udt/build/arduino.avr.uno/rx_udt.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
| `NCS(7 SEG)/LoraNCSrecv_reliable/build/arduino.avr.uno/LoraNCSrecv_reliable.ino.eep` | compiler intermediate (empty EEPROM image) |
| `NCS(7 SEG)/LoraNCSrecv_reliable/build/arduino.avr.uno/LoraNCSrecv_reliable.ino.elf` | compiler intermediate; rebuilt from source |
| `NCS(7 SEG)/LoraNCSrecv_reliable/build/arduino.avr.uno/LoraNCSrecv_reliable.ino.with_bootloader.bin` | raw binary duplicate of the .with_bootloader.hex |
