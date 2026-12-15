# Power: LoRa Nurse Call Node / Gateway (with acknowledgements)

A nurse call firmware for Arduino (ATmega328) and LoRa, where each message is acknowledged. The **same sketch** builds either a **bed node** (with call buttons) or the **gateway** (which drives the display), depending on `NODE_ID`. Nodes send events to the gateway and wait for an acknowledgement. They can also include their battery level.

> ⚠️ **This folder is incomplete. The sketch will not compile as it is.**
> `power.ino` includes four local files that were **not** in the uploaded zip:
> `debug.h`, `nurse.h`, `wireless.h` and `scheduler.h` (and their `.cpp` files).
> These provide the `LoraP2p` radio and packet layer, the `Nurse` button handler, `addEvery()`/`removeEvery()` from the scheduler, the `DEBUG_*` macros, and the pin names `STICKER_LED`, `DOOR_INDICATOR` and `BUTTON_E1`–`BUTTON_E3`. Add them to this folder to make it build.

## Roles

| `NODE_ID` | Role |
|---|---|
| `0x01` | **Gateway**: receives events from the nodes and drives the display over serial |
| `0x11`, `0x12`, … | **Bed node**: the bed number is `NODE_ID − 0x10` (so `0x11` = bed 1) |

Set `NODE_ID` at the top of the sketch before uploading. Each node must have a different ID.

## Event codes (node → gateway)

| Code | Button |
|---|---|
| `0x12` | Nurse call |
| `0x13` | Reset |
| `0x14` | Emergency |
| `0x15` / `0x16` / `0x17` | Extra buttons 1 / 2 / 3 |

Each event is sent to the gateway (`0x01`) as a DATA packet. While a node is waiting for the acknowledgement for one event, it ignores further presses of that button. In battery mode, a second byte carries the battery level as a percentage. This is calculated from the supply voltage, where 3.2 V = 0 % and 4.5 V or more = 100 %.

## Node behaviour

| Mode | Sticker LED | Button order |
|---|---|---|
| Mains power | On after Call, blinks after Emergency, off after Reset | Must follow Call → Emergency → Reset |
| Battery | On after any press | Any order |

## Gateway serial output (2400 baud)

At start-up, the gateway sends `?` 4 times.

**Nurse call:** the gateway keeps a list of the last **5** beds that called, with the newest first. After each call, it sends one line per row for all 5 rows, in this form:

```
a<addr><HH><addr+1><LL>0b
```

- `addr` is row × 2, written as 2 decimal digits.
- `HH` and `LL` are the bed number split into two 2-digit halves.

**Other events** are sent as text: `RESET,<bed>`, `EMER,<bed>`, `EXTRA1,<bed>`, `EXTRA2,<bed>` or `EXTRA3,<bed>`.

The door indicator turns on with every event and turns off after 5 seconds.

## Known issues

- **Missing files:** see the warning at the top.
- **`BATTERY 0` doesn't switch to mains mode.** The code checks `#ifndef BATTERY`, which only asks whether `BATTERY` is defined, not what its value is. Because the sketch has `#define BATTERY 0`, it always builds in **battery mode**. To get mains-power behaviour, **delete** the `#define BATTERY` line, or change the checks to `#if !BATTERY`.
- **Extra buttons share the nurse call's acknowledgement tracking.** Extra buttons 1–3 use the same acknowledgement flag as the nurse call, so while one is waiting for its acknowledgement, the others are ignored.
