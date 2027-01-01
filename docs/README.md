# FCU Firmware documentation

Start here if you are choosing which document to open.

## Operator and integrator

| Document | What it is |
| --- | --- |
| [user-manual.md](user-manual.md) | Front panel, Automatic mode, Automatic fan, inner and outer fan-loop tuning, diagnostics (Fan/Valve Why), full Modbus extras, flashing and ST-LINK hookup, faults, IR notes |
| [outer-fan-loop.md](outer-fan-loop.md) | FW487 outer fan loop: Automatic-fan demand, stored demand, approach and setpoint rules, valve hold, faults, and fixed speeds |
| [home-assistant/README.md](home-assistant/README.md) | Home Assistant Modbus starter YAML: one shared serial hub, one loaded package per FCU, and a package include for each unit |
| [../reference/Chiltrix-Modbus-protocol.md](../reference/Chiltrix-Modbus-protocol.md) | Original Chiltrix Modbus register table |
| [../reference/Chiltrix-CXI-manual.pdf](../reference/Chiltrix-CXI-manual.pdf) | OEM CXI install / operation manual |

## Firmware and hardware design

| Document | What it is |
| --- | --- |
| [MXLK08 Fan Coil Firmware Spec.md](MXLK08%20Fan%20Coil%20Firmware%20Spec.md) | Replacement firmware requirements, control logic, full Modbus map |
| [Appliance Control Board (MXLK08-P10) — Plain-English Guide.md](Appliance%20Control%20Board%20(MXLK08-P10)%20—%20Plain-English%20Guide.md) | Board tour, connectors, isolation, display pin map |
| [../firmware/spare-control-logic/README.md](../firmware/spare-control-logic/README.md) | Living notes for the main spare-board image (includes ST-LINK / soft-UART console) |
| [../AGENT_CONTEXT.md](../AGENT_CONTEXT.md) | Maintainer / coding-agent handoff (not an operator manual) |

## Verification

| Document | What it is |
| --- | --- |
| [FCU Controller Test Plan.md](FCU%20Controller%20Test%20Plan.md) | How to run the campaign; seasons; caveats |
| [FCU Controller Test Matrix.xlsx](FCU%20Controller%20Test%20Matrix.xlsx) | Pass / Fail rows (campaign source of truth) |

## Bring-up (developmental)

Early board inspection, first-power notes, and calibration source data. Not the day-to-day operator manual.

| Document | What it is |
| --- | --- |
| [bring-up/MXLK08-P10 Board Test Checklist.md](bring-up/MXLK08-P10%20Board%20Test%20Checklist.md) | Unpowered inspection and early powered checks |
| [bring-up/Thermistor Table.xlsx](bring-up/Thermistor%20Table.xlsx) | NTC resistance chart data |

## IR capture evidence (developers)

One folder: [`ir/`](ir/). Start at [`ir/README.md`](ir/README.md) for the written IR reports. The raw pulse dumps were removed.

## Documentation hygiene

| Document | What it is |
| --- | --- |
| [docs-consolidation-plan.md](docs-consolidation-plan.md) | Inventory, overlap map, recommended merges and target tree |
