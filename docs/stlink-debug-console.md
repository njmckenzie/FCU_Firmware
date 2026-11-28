# ST-LINK and debug text (spare CXI FCU board)

Plain English for Nate. Blank line between items.

## Short answer

Your ST-LINK V2 **cannot** show human-readable debug messages by itself.

PROG1 is only **RST / GND / SWIM / +5 V**. SWIM is for flashing and for gdb pause — there is no printf stream on that wire.

Standalone ST-LINK V2 has **no Virtual COM Port** for the target. (Nucleo ST-LINK/V2-1 and STLINK-V3 do, but only when a separate MCU UART is wired into the probe — we do not have that on this board.)

## What to use instead

### 1. Best path — Modbus (already on the bench)

Use the USB–RS-485 adapter you already use with mbpoll.

Live why-codes: **46920** (valve), **46921** (fan).

Event history (FW **409+**): **46930–46939** — each ring slot packs **lo = valve_why**, **hi = fan_why**. Sequence counter is **46930**.

No new solder. No new clip. Does not touch DHT22 / CN6.

### 2. Optional text lines — clip on PB7 (no solder)

Firmware soft-UART TX on **PB7 / package pin 14** when you write **28504 = 2**.

1. Flash FW 409 only after Nate OK (spare board).
2. Write holding **28504 = 2**.
3. Clip USB–TTL **RX** to **PB7 / package pin 14** (IC hook on the LQFP on the back of the board).
4. Clip USB–TTL **GND** to **PROG1 GND**.
5. Do not feed USB–TTL **5 V** into the board while Korad is on **EC6+**.
6. Open a serial terminal at **9600 8N1**.
7. On each why-code change you get a short line such as `V0C F07` (hex codes — same meanings as 46920/46921).

ST-LINK stays on **SWIM / GND / RST** for programming only. The console is the USB–TTL adapter, not the ST-LINK.

When **28504** is 0 or 1, **PB7 / pin 14** stays a scope timing tick (as before).

### 3. Paths that do not work well here

**UART1 hardware TX on PA4 / package pin 9** — that pin drives ULN → RLY3 → CN5. Using it as UART would chatter the unused on/off relay. Do not.

**OpenOCD / gdb over SWIM** — useful to inspect memory when something will not start, but pausing freezes the fan loop, Modbus, and display. Not for live control verification.

**Repurposing CN6 / DHT22** — leave the sensor hookup alone.

## Verbosity summary (28504)

| Value | Effect |
|---|---|
| 0 | Compact; live why-codes + event ring still work |
| 1 | Also fills 46924–46929 |
| 2 | Same as 1, plus PB7 soft-UART TX |

## Related files

- `firmware/spare-control-logic/README.md` — bench steps and register table
- `AGENT_CONTEXT.md` — pin map and Modbus map
