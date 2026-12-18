# Home Assistant starter package for Chiltrix / MXLK08 FCU Modbus

Ready-to-copy YAML for one fan coil on RS-485, using the registers recommended in the firmware user manual §6. No firmware flash is required.

## Where these files live on the Home Assistant machine

Home Assistant keeps its YAML under the **config directory**. On Home Assistant OS / Supervised that is usually `/config` (what you see in Studio Code Server / File Editor). On Container / Core it is whatever you mounted as the config folder (often `/config` inside the container).

Copy the starter so it looks like this:

```text
/config/                          ← Home Assistant config directory
├── configuration.yaml            ← main file HA always loads
├── packages/
│   ├── fcu_hub.yaml              ← load this (hub + example FCU)
│   └── fcu_unit_example.yaml     ← cookie cutter only; do not load twice
└── … (automations.yaml, etc.)
```

### What goes where

| Place | What belongs there |
| --- | --- |
| **`/config/configuration.yaml`** | Short pointers only: `default_config:`, and a `homeassistant.packages:` entry that includes `packages/fcu_hub.yaml`. Do not paste the full Modbus register list here. |
| **`/config/packages/fcu_hub.yaml`** | The Modbus serial hub (`fcu_rs485`), all poll/write entities for each FCU, and the template selects/numbers for mode, fan, and setpoints. This is the live package. |
| **`/config/packages/fcu_unit_example.yaml`** | A copy-rename template for a second (third, …) FCU. Keep it as a reference. After you paste a new unit into `fcu_hub.yaml`, you normally leave this file unloaded so you do not open a second serial hub on the same USB adapter. |

### How the starter maps

1. HA reads `/config/configuration.yaml`.  
2. That file pulls in the package `fcu_hub` from `packages/fcu_hub.yaml`.  
3. `fcu_hub.yaml` defines one Modbus connection named `fcu_rs485` (your USB–RS485 port, 9600 8N1) and the example unit at slave address **15**.  
4. Extra FCUs stay on that same hub: duplicate the entity blocks, change names / `unique_id` / `device_address` (and `slave` in template writes). Use `fcu_unit_example.yaml` as the text to copy from.

## What you get in this folder (repo copy)

| File | Role |
| --- | --- |
| `configuration.yaml` | Snippet to merge into `/config/configuration.yaml`. |
| `packages/fcu_hub.yaml` | One serial Modbus hub plus a full example FCU at slave **15**. |
| `packages/fcu_unit_example.yaml` | Same FCU entity set as a copy-rename cookie cutter. |

## Bus settings (from the user manual)

- Protocol: Modbus RTU over RS-485  
- Baud / framing: **9600 8N1**  
- Slave address: parameter **14** / holding **28321** (default **15**)  
- Register numbers match the manual (no “minus one” offset)  
- Temperature wire units: holding **28420** (default **1** = tenths °F). This starter scales with `0.1` and labels °F.

## Registers covered

**Polls (inputs):** 46801 room temp, 46805 valve, 46808–46813 faults / humidity / DHT temp / DHT fault.

**Writes:** 28301 power (switch), 28302 mode, 28303 fan speed, 28310 cool setpoint, 28311 heat setpoint.

**Helpers:** 28420 (confirm units), 46920 / 46921 (valve why / fan why).

Mode and fan use template **selects**; setpoints use template **numbers** that write tenths to the board (72 °F → register 720). Home Assistant’s Modbus integration has no built-in number/select entity for holdings.

## Install (one FCU)

1. On the HA machine, create `/config/packages/` if it does not exist.  
2. Copy `packages/fcu_hub.yaml` and `packages/fcu_unit_example.yaml` from this folder into `/config/packages/`.  
3. Merge the `homeassistant.packages` block from this folder’s `configuration.yaml` into `/config/configuration.yaml` (keep `default_config:` if you already use it).  
4. Edit `/config/packages/fcu_hub.yaml` and set `port` to your USB–RS485 device (for example `/dev/ttyUSB0` or `/dev/serial/by-id/...`).  
5. Developer Tools → YAML → Check configuration, then restart Home Assistant.  
6. Confirm entities such as `sensor.fcu_example_room_temperature` and `switch.fcu_example_power`.

## Add more FCUs (same adapter)

Home Assistant does **not** expand one Modbus “device template” across many slaves. Do **not** open a second `type: serial` hub on the same USB port.

1. Copy from `packages/fcu_unit_example.yaml` and search-replace names, `unique_id` prefixes, and the slave address (must match that board’s **28321**).  
2. Paste the new `sensors`, `binary_sensors`, and `switches` entries into `/config/packages/fcu_hub.yaml` under the existing hub `fcu_rs485`.  
3. Paste the new `template:` selects/numbers into `fcu_hub.yaml` as well (or load a renamed unit file as a package **for templates only**).  
4. Restart and test the new slave.

Keep poll intervals moderate (this starter uses about 10 s). The board saves EEPROM only when a setting actually changes.

## Notes

- Dehumidify (**28302 = 2**) is rejected with Modbus exception 03 if the DHT22 is unhealthy.  
- Faulty temperature registers read **32767**; sensors use `nan_value: 32767`.  
- This starter does not list every register in the full map—only the §6 HA tip set plus units/why helpers. Expand from the user manual if you need coil temp, rpm, PID, and so on.  
- Source of register meanings: [user-manual.md](../user-manual.md) §6 (Modbus overview for Home Assistant).
