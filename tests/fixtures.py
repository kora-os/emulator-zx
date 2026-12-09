#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate original 48K test programs for the three supported formats."""

from functools import reduce
from operator import xor
from pathlib import Path
import struct
import sys


def block(flag, data):
    payload = bytes([flag]) + data
    return payload + bytes([reduce(xor, payload)])


def write_fixtures(out):
    out.mkdir(parents=True, exist_ok=True)
    # 10 BORDER 2: PRINT "GOZX": PAUSE 0
    line = b'\xe7\x32\x0e\x00\x00\x02\x00\x00:\xf5"GOZX":\xf2\x30\x0e\x00\x00\x00\x00\x00\x0d'
    basic = b"\x00\x0a" + struct.pack("<H", len(line)) + line
    tape = (block(0, b"\x00GOZX PILOT" + struct.pack("<HHH", len(basic), 10, len(basic))),
            block(255, basic))
    (out / "pilot.tap").write_bytes(b"".join(struct.pack("<H", len(b)) + b for b in tape))
    (out / "pilot.tzx").write_bytes(b"ZXTape!\x1a\x01\x14" + b"".join(
        b"\x10" + struct.pack("<HH", 1000, len(b)) + b for b in tape))
    # Version 1 48K snapshot. Poll A and show red while held, green otherwise.
    header = bytearray(30)
    struct.pack_into("<HH", header, 6, 0x8000, 0xc000)
    header[12] = 4 << 1
    ram = bytearray(0xc000)
    ram[0x1800:0x1b00] = bytes([0x21]) * 768
    code = bytes.fromhex("01 fe fd ed 78 0f 3e 02 30 02 3e 04 d3 fe 18 f3")
    ram[0x4000:0x4000 + len(code)] = code
    (out / "pilot.z80").write_bytes(header + ram)


if __name__ == "__main__":
    write_fixtures(Path(sys.argv[1]))
