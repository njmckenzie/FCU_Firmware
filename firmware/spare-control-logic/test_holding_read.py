#!/usr/bin/env python3
"""Check that one STM8 image returns stored holdings 28308 through 28314.

The image is loaded in the STM8 simulator. Known settings are planted in
RAM. Each holding is then read by a direct holding_get call, by a
single-register Modbus reply, and by block Modbus replies.

A correct image returns the planted settings. An image with the SDCC
4.2.0 A-overwrite fault returns the caller loop index instead, and this
check exits with status 1.

Usage:
  python3 test_holding_read.py path/to/image.ihx
"""

import hashlib
import pathlib
import re
import shutil
import subprocess
import sys

# Planted settings. These RAM addresses are the linked g_set layout used
# by the FW488 and FW489 images checked here.
PLANTS = {
    0x001C: 1,   # on_off
    0x001D: 4,   # mode
    0x001E: 6,   # fan
    0x001F: 86,  # upper limit
    0x0020: 46,  # lower limit
    0x0021: 78,  # cool setpoint
    0x0022: 68,  # heat setpoint
    0x0023: 5,   # comfort floor
    0x0031: 1,   # Modbus units Fahrenheit
    0x003A: 16,  # Modbus address
}

EXPECTED = {
    28308: 86,
    28309: 46,
    28310: 780,
    28311: 680,
    28312: 780,
    28313: 680,
    28314: 5,
}


def load_ihx(path):
    mem = {}
    for line in pathlib.Path(path).read_text().splitlines():
        if not line.startswith(":"):
            continue
        count = int(line[1:3], 16)
        addr = int(line[3:7], 16)
        kind = int(line[7:9], 16)
        data = bytes.fromhex(line[9:9 + count * 2])
        if kind == 0:
            for i, byte in enumerate(data):
                mem[addr + i] = byte
        elif kind == 1:
            break
    return mem


def find_holding_get(mem):
    hits = []
    for addr in range(0x8000, 0xFFFC):
        if (mem.get(addr) == 0x88 and mem.get(addr + 1) == 0xA3
                and mem.get(addr + 2) == 0x6E and mem.get(addr + 3) == 0x8D):
            hits.append(addr)
    if len(hits) != 1:
        raise SystemExit("holding_get entry was not found once in the image")
    return hits[0]


def find_reply(mem, holding):
    calls = []
    hi, lo = (holding >> 8) & 0xFF, holding & 0xFF
    for addr in range(0x8000, 0xFFFE):
        if mem.get(addr) == 0xCD and mem.get(addr + 1) == hi and mem.get(addr + 2) == lo:
            calls.append(addr)
    if len(calls) != 1:
        raise SystemExit("the holding_get call from the Modbus reply was not found once")
    call = calls[0]
    reply = None
    for addr in range(call, call - 160, -1):
        if mem.get(addr) == 0x52 and mem.get(addr + 1) == 0x49:
            reply = addr
            break
    if reply is None:
        raise SystemExit("mb_reply_regs entry was not found")
    transmit = None
    addr = reply
    end = reply + 0x160
    while addr < end:
        if mem.get(addr) == 0xCD:
            target = (mem.get(addr + 1) << 8) | mem.get(addr + 2)
            if mem.get(target) == 0x52 and mem.get(target + 1) == 0x04:
                transmit = target
            addr += 3
        else:
            addr += 1
    if transmit is None:
        raise SystemExit("mb_tx entry was not found")
    return reply, transmit


def simulator():
    for name in ("sstm8", "ucsim_stm8"):
        path = shutil.which(name)
        if path:
            return path
    raise SystemExit("no STM8 simulator found (sstm8 or ucsim_stm8)")


def run_sim(binary, commands):
    proc = subprocess.run(
        [binary, "-t", "STM8S105", "-b", "-P"],
        input=("\n".join(commands) + "\n").encode(),
        capture_output=True,
        timeout=20,
    )
    return proc.stdout.decode("latin1", "replace")


def plant_commands(image):
    commands = ['file "%s"' % image]
    for addr, value in PLANTS.items():
        commands.append("set memory rom 0x%04x %d" % (addr, value))
    return commands


def holding_call(binary, image, holding, addr, incoming_a):
    commands = plant_commands(image)
    commands += [
        "set memory rom 0x0100 0x81",
        "set memory rom 0x16ff 0x00",
        "set memory rom 0x16fe 0x01",
        "set memory rom 0x16fd 0x00",
        "let SP=0x16fd",
        "let A=%d" % incoming_a,
        "let X=%d" % addr,
        "pc 0x%04x" % holding,
        "break 0x0100",
        "run",
        "expression /u X",
        "quit",
    ]
    text = run_sim(binary, commands)
    value = None
    seen_stop = False
    for line in text.splitlines():
        if line.startswith("Stop at 0x000100"):
            seen_stop = True
        elif seen_stop and re.fullmatch(r"\d+", line.strip()):
            value = int(line.strip())
    if value is None:
        raise SystemExit("holding_get %d did not return to the simulator stub" % addr)
    return value


def modbus_read(binary, image, reply, transmit, start, qty):
    commands = plant_commands(image)
    commands += [
        "let SP=0x16ff",
        "set memory rom 0x16ff %d" % (qty & 0xFF),
        "let SP=0x16fe",
        "set memory rom 0x16fe %d" % ((qty >> 8) & 0xFF),
        "set memory rom 0x16fd 0x00",
        "set memory rom 0x16fc 0x01",
        "set memory rom 0x16fb 0x00",
        "let SP=0x16fb",
        "let A=3",
        "let X=%d" % start,
        "pc 0x%04x" % reply,
        "break 0x%04x" % transmit,
        "run",
        "expression /u X",
        "expression /u A",
        "dump rom 0x16b3 0x1700",
        "quit",
    ]
    text = run_sim(binary, commands)
    values = []
    raw = []
    seen_stop = False
    for line in text.splitlines():
        if line.startswith("Stop at"):
            seen_stop = True
        elif seen_stop and not raw and re.fullmatch(r"\d+", line.strip()):
            values.append(int(line.strip()))
        elif seen_stop and line.startswith("0x"):
            parts = line.split()
            for token in parts[1:]:
                if re.fullmatch(r"[0-9a-fA-F]{2}", token):
                    raw.append(int(token, 16))
                else:
                    break
    if len(values) < 2 or not raw:
        raise SystemExit("Modbus read %d count %d did not reach transmit" % (start, qty))
    frame = raw[:values[1]]
    if len(frame) < 5 or frame[0] != 16 or frame[1] != 3:
        raise SystemExit("Modbus read %d count %d returned an unexpected frame" % (start, qty))
    count = frame[2]
    regs = []
    for i in range(count // 2):
        regs.append((frame[3 + 2 * i] << 8) | frame[4 + 2 * i])
    return regs


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 test_holding_read.py image.ihx")
    image = sys.argv[1]
    digest = hashlib.sha256(pathlib.Path(image).read_bytes()).hexdigest()
    mem = load_ihx(image)
    holding = find_holding_get(mem)
    reply, transmit = find_reply(mem, holding)
    binary = simulator()
    failures = []

    print("image sha256 %s" % digest)
    print("simulator %s" % binary)
    print("holding_get 0x%04x mb_reply_regs 0x%04x mb_tx 0x%04x" % (holding, reply, transmit))

    for addr, expect in EXPECTED.items():
        for incoming_a in (0, 7):
            got = holding_call(binary, image, holding, addr, incoming_a)
            if got != expect:
                failures.append(
                    "holding_get %d with A=%d returned %d, expected %d"
                    % (addr, incoming_a, got, expect)
                )

    for addr, expect in EXPECTED.items():
        regs = modbus_read(binary, image, reply, transmit, addr, 1)
        got = regs[0] if regs else None
        if got != expect:
            failures.append("single read %d returned %s, expected %d" % (addr, got, expect))

    block = modbus_read(binary, image, reply, transmit, 28308, 7)
    want = [EXPECTED[addr] for addr in range(28308, 28315)]
    if block != want:
        failures.append("block 28308 count 7 returned %s, expected %s" % (block, want))

    pair = modbus_read(binary, image, reply, transmit, 28310, 2)
    if pair != [780, 680]:
        failures.append("block 28310 count 2 returned %s, expected [780, 680]" % pair)

    wide = modbus_read(binary, image, reply, transmit, 28301, 29)
    if len(wide) < 14 or wide[7:14] != want:
        got = wide[7:14] if len(wide) >= 14 else wide
        failures.append("block 28301 count 29 returned %s for 28308-28314, expected %s" % (got, want))

    if failures:
        print("FAIL %s" % digest)
        for item in failures:
            print(item)
        return 1
    print("PASS %s" % digest)
    return 0


if __name__ == "__main__":
    sys.exit(main())
