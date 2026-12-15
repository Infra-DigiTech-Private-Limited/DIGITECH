# Hardware: GPS Master / Slave Clock System (LoRa)

Wiring diagrams for every unit, drawn from the pin definitions in the firmware.
Pins marked `*` and lines marked *inferred* must be checked against the PCB.

| Diagram | Unit |
|---|---|
| [relay-transmitter.svg](circuit-diagrams/relay-transmitter.svg) | LoRa GPS Relay (SIM28): Transmitter |
| [relay-receiver.svg](circuit-diagrams/relay-receiver.svg) | LoRa GPS Relay (SIM28): Clock Receiver |
| [low-range-master-stm32.svg](circuit-diagrams/low-range-master-stm32.svg) | Low Range: GPS Master (STM32) |
| [low-range-booster.svg](circuit-diagrams/low-range-booster.svg) | Low Range: LoRa Booster (Repeater) |
| [low-range-clock-receiver.svg](circuit-diagrams/low-range-clock-receiver.svg) | Low Range: Clock Receiver |
| [high-range-master-uno.svg](circuit-diagrams/high-range-master-uno.svg) | High Range: GPS Master (UNO + E22) |
| [high-range-clock-receiver.svg](circuit-diagrams/high-range-clock-receiver.svg) | High Range: Clock Receiver (UNO + E22) |
| [high-range-status-tft-stm32.svg](circuit-diagrams/high-range-status-tft-stm32.svg) | High Range: Master Status TFT (STM32) |

All diagrams in one printable file: [GPS_Master_Slave_Clock_Circuit_Diagrams_v1.pdf](GPS_Master_Slave_Clock_Circuit_Diagrams_v1.pdf)
