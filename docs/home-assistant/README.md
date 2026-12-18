# Home Assistant starter package for Chiltrix / MXLK08 FCU Modbus

This folder holds ready-to-copy YAML for fan coils on one RS-485 adapter. It uses the registers recommended in the firmware user manual, section 6. No firmware flash is required.

## Where these files live on the Home Assistant machine

Home Assistant keeps its YAML under the config directory. On Home Assistant OS or Supervised, that directory is usually `/config`. On Container or Core, it is the folder you mounted as the config folder.

Copy the starter so the live layout looks like this:

```text
/config/
├── configuration.yaml
└── packages/
    ├── fcu_hub.yaml
    └── fcu_example.yaml
```

`configuration.yaml` is the main file Home Assistant always loads.

`packages/fcu_hub.yaml` is the shared hub. It owns the only RS-485 serial connection. The hub name stays `fcu_rs485`.

`packages/fcu_example.yaml` is the loaded example FCU. It is slave address 15. Each additional FCU gets its own package file, named with a lowercase slug such as `packages/fcu_living_room.yaml`.

### What goes where

`/config/configuration.yaml` holds only short pointers. It keeps `default_config:` and a `homeassistant.packages:` block that includes the hub and one package per FCU. Do not paste the full Modbus register list here.

`/config/packages/fcu_hub.yaml` holds the one Modbus serial hub named `fcu_rs485`. It also holds every loaded FCU's poll sensors, binary sensors, and power switch. Those Modbus entities have to stay under this one hub.

`/config/packages/fcu_example.yaml` holds that unit's template select and number helpers for mode, fan speed, and setpoints. A copied room file, such as `fcu_living_room.yaml`, holds the same helpers for that room after you change the names and the slave address.

### How the starter maps

Home Assistant reads `/config/configuration.yaml`.

That file loads the package `fcu_hub` from `packages/fcu_hub.yaml` and the package `fcu_example` from `packages/fcu_example.yaml`.

`fcu_hub.yaml` defines one Modbus connection named `fcu_rs485`. That connection uses your USB–RS485 port at 9600 8N1. The example unit on that hub uses slave address 15.

`fcu_example.yaml` adds the example unit's mode, fan, and setpoint helpers. Those helpers write through the hub named `fcu_rs485`.

## Why each FCU is not a second serial hub

Home Assistant package merge concatenates Modbus hub lists. It does not merge two hubs that share the same name.

An FCU package therefore cannot add sensors to the existing hub. If an FCU file repeats the serial hub named `fcu_rs485`, Home Assistant treats that as a second hub. It keeps the first hub and does not load the later one, so that room's Modbus entities disappear. A second hub on the same USB port is rejected for the same reason.

A hub with no entities is also not loaded. The serial settings and every FCU's Modbus entity lists stay in `fcu_hub.yaml`.

Package names must be lowercase slugs. Use names such as `fcu_hub`, `fcu_example`, and `fcu_living_room`. A name such as `fcu_Living_Room` is not loaded.

Each FCU needs a unique slave address, unique entity names, and unique `unique_id` values. The hub name stays `fcu_rs485` for every unit.

## What you get in this folder

`configuration.yaml` is the snippet to merge into `/config/configuration.yaml`. It includes the hub and the example FCU package.

`packages/fcu_hub.yaml` is the one serial Modbus hub, plus the example unit's Modbus sensors, binary sensors, and power switch at slave 15.

`packages/fcu_example.yaml` is the loaded example FCU package. It holds that unit's template helpers. Copy this file when you add another room.

## Bus settings

The protocol is Modbus RTU over RS-485.

The baud rate and framing are 9600 8N1.

The slave address is parameter 14, holding register 28321. The default is 15.

Register numbers match the manual. There is no minus-one offset.

Temperature wire units come from holding 28420. The default is 1, which means tenths of a degree Fahrenheit. This starter scales with `0.1` and labels the values as °F.

## Registers covered

The starter polls input registers 46801 for room temperature, 46805 for the valve, and 46808 through 46813 for faults, humidity, DHT temperature, and the DHT fault.

It writes holding registers 28301 for power, 28302 for mode, 28303 for fan speed, 28310 for the cool setpoint, and 28311 for the heat setpoint.

It also reads helper registers 28420 for temperature units, 46920 for valve why, and 46921 for fan why.

Mode and fan use template selects. Setpoints use template numbers that write tenths to the board, so 72 °F becomes register value 720. Home Assistant's Modbus integration has no built-in number or select entity for holding registers.

## Install the example FCU

1. On the Home Assistant machine, create `/config/packages/` if it does not already exist.

2. Copy `packages/fcu_hub.yaml` and `packages/fcu_example.yaml` from this folder into `/config/packages/`.

3. Merge the `homeassistant.packages` block from this folder's `configuration.yaml` into `/config/configuration.yaml`. Keep `default_config:` if you already use it.

4. Edit `/config/packages/fcu_hub.yaml` and set `port` to your USB–RS485 device, for example `/dev/ttyUSB0` or a `/dev/serial/by-id/...` path.

5. Open Developer Tools, then YAML, then Check configuration, and then restart Home Assistant.

6. Confirm that entities such as `sensor.fcu_example_room_temperature` and `switch.fcu_example_power` appear. Also confirm the mode and fan selects and the setpoint controls.

## Add another FCU on the same adapter

Home Assistant does not expand one Modbus device template across many slaves. Do not open a second `type: serial` hub on the same USB port. Do not put a serial hub in an FCU file.

1. Copy `packages/fcu_example.yaml` to a new lowercase file, for example `packages/fcu_living_room.yaml`.

2. In that copy, replace `FCU Example` with the room name, replace `fcu_example` with a matching slug such as `fcu_living_room`, and replace slave address 15 with that board's address from holding 28321.

3. Add one package line in `configuration.yaml`, for example `fcu_living_room: !include packages/fcu_living_room.yaml`.

4. Copy the example unit's `sensors`, `binary_sensors`, and `switches` entries from `packages/fcu_hub.yaml`. Paste the copies under the existing hub named `fcu_rs485`. Give them the same new names, `unique_id` values, and `device_address` as the new room file.

5. Restart Home Assistant and confirm that both rooms still appear.

Keep poll intervals moderate. This starter uses about 10 seconds. The board saves EEPROM only when a setting actually changes.

## Notes

Dehumidify, which is holding 28302 value 2, is rejected with Modbus exception 03 if the DHT22 is unhealthy.

Faulty temperature registers read 32767. The temperature sensors use `nan_value: 32767`.

This starter does not list every register in the full map. It covers the section 6 Home Assistant tip set, plus the units and why helpers. Expand from the user manual if you need coil temperature, rpm, PID, and similar values.

Register meanings are in [user-manual.md](../user-manual.md), section 6.
