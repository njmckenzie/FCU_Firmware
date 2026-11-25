#!/usr/bin/env python3
"""Build therm_table.h for spare-sensor-display from the manual chart.

Pull-ups match AGENT_CONTEXT (room 5.1 kΩ, coil 4.7 kΩ). If those
change in main.c, update ROOM_PU / COIL_PU here and regenerate.
"""

from pathlib import Path

# (temp_C, R_kOhm) — same chart as tools/therm.py / docs Thermistor Table
DATA = [
    (-30, 63.7306), (-29, 60.3223), (-28, 57.1180), (-27, 54.1043),
    (-26, 51.2386), (-25, 48.5994), (-24, 46.0860), (-23, 43.7182),
    (-22, 41.4868), (-21, 39.3832), (-20, 37.3992), (-19, 35.5274),
    (-18, 33.7607), (-17, 32.0927), (-16, 30.5172), (-15, 29.0286),
    (-14, 27.6216), (-13, 26.2913), (-12, 25.0330), (-11, 23.8424),
    (-10, 22.7155), (-9, 21.6486), (-8, 20.6380), (-7, 19.6806),
    (-6, 18.7732), (-5, 17.9129), (-4, 17.0970), (-3, 16.3230),
    (-2, 15.5886), (-1, 14.8913), (0, 14.2293), (1, 13.6017),
    (2, 13.0057), (3, 12.4393), (4, 11.9011), (5, 11.3894),
    (6, 10.9028), (7, 10.4399), (8, 9.9995), (9, 9.5802),
    (10, 9.1810), (11, 8.8008), (12, 8.4385), (13, 8.0934),
    (14, 7.7643), (15, 7.4506), (16, 7.1513), (17, 6.8658),
    (18, 6.5934), (19, 6.3333), (20, 6.0850), (21, 5.8479),
    (22, 5.6213), (23, 5.4048), (24, 5.1978), (25, 5.0000),
    (26, 4.8108), (27, 4.6298), (28, 4.4566), (29, 4.2909),
    (30, 4.1323), (31, 3.9804), (32, 3.8349), (33, 3.6955),
    (34, 3.5620), (35, 3.4340), (36, 3.3113), (37, 3.1937),
    (38, 3.0809), (39, 2.9727), (40, 2.8688), (41, 2.7692),
    (42, 2.6735), (43, 2.5816), (44, 2.4934), (45, 2.4087),
    (46, 2.3273), (47, 2.2491), (48, 2.1739), (49, 2.1016),
    (50, 2.0321), (51, 1.9656), (52, 1.9015), (53, 1.8399),
    (54, 1.7804), (55, 1.7232), (56, 1.6680), (57, 1.6149),
    (58, 1.5636), (59, 1.5142), (60, 1.4666), (61, 1.4206),
    (62, 1.3763), (63, 1.3336), (64, 1.2923), (65, 1.2526),
    (66, 1.2142), (67, 1.1771), (68, 1.1413), (69, 1.1068),
    (70, 1.0734), (71, 1.0412), (72, 1.0100), (73, 0.9800),
    (74, 0.9509), (75, 0.9228), (76, 0.8957), (77, 0.8695),
    (78, 0.8441), (79, 0.8196), (80, 0.7959), (81, 0.7730),
    (82, 0.7508), (83, 0.7293), (84, 0.7086), (85, 0.6885),
    (86, 0.6690), (87, 0.6502), (88, 0.6320), (89, 0.6144),
    (90, 0.5973), (91, 0.5808), (92, 0.5647), (93, 0.5492),
    (94, 0.5342), (95, 0.5196), (96, 0.5055), (97, 0.4919),
    (98, 0.4786), (99, 0.4658), (100, 0.4533),
]

ADC_FS = 1023.0
ROOM_PU = 5.1  # kΩ — AGENT_CONTEXT room pull-up
COIL_PU = 4.7  # kΩ — AGENT_CONTEXT coil pull-up

OUT = Path(__file__).resolve().parents[1] / "firmware" / "spare-sensor-display" / "therm_table.h"


def adc_of(rk: float, pu: float) -> int:
    return int(round(ADC_FS * rk / (rk + pu)))


def tenths_f(tc: int) -> int:
    return int(round((tc * 9.0 / 5.0 + 32.0) * 10.0))


def build(pu: float):
    rows = [(adc_of(rk, pu), tenths_f(tc)) for tc, rk in DATA]
    out = []
    last = 9999
    for adc, tf in rows:
        if adc < last:
            out.append((adc, tf))
            last = adc
    return out


def emit(table, name: str) -> list[str]:
    lines = [f"static const therm_point_t {name}[THERM_TABLE_LEN] = {{"]
    for adc, tf in table:
        lines.append(f"    {{ {adc}u, {tf} }},")
    lines.append("};")
    return lines


def main() -> None:
    room = build(ROOM_PU)
    coil = build(COIL_PU)
    assert len(room) == len(coil)

    lines = [
        "/* Auto-generated from tools/therm.py chart + AGENT_CONTEXT pull-ups.",
        "   ADC = round(1023 * R / (R + Rpull)). Temp in tenths °F.",
        "   Tables sorted high-ADC (cold) → low-ADC (hot).",
        "   Regenerate: python3 tools/gen_therm_table.py",
        "   Pull-ups are #defines in main.c — if you change them, regenerate. */",
        "",
        "#ifndef THERM_TABLE_H",
        "#define THERM_TABLE_H",
        "",
        f"#define THERM_ROOM_PULLUP_KOHM_X10  {int(ROOM_PU * 10)}  /* 5.1 kΩ */",
        f"#define THERM_COIL_PULLUP_KOHM_X10  {int(COIL_PU * 10)}  /* 4.7 kΩ */",
        f"#define THERM_TABLE_LEN  {len(room)}",
        "",
        "typedef struct {",
        "    unsigned int adc;   /* expected count at this point */",
        "    int tenths_f;       /* temperature ×10 °F */",
        "} therm_point_t;",
        "",
        "/* Room: 5.1 kΩ pull-up to VDDA */",
    ]
    lines.extend(emit(room, "THERM_ROOM"))
    lines.append("")
    lines.append("/* Coil: 4.7 kΩ pull-up to VDDA */")
    lines.extend(emit(coil, "THERM_COIL"))
    lines.append("")
    lines.append("#endif")
    lines.append("")

    OUT.write_text("\n".join(lines))
    print(f"wrote {OUT} ({len(room)} points each)")


if __name__ == "__main__":
    main()
