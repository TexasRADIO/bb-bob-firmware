#!/usr/bin/env python3
"""src/bb_lcd.inc is the pinned vendor LCD driver with one table changed: the full panel setup."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TABLE = re.compile(r"/\* ST7789V init:.*?\*/\nstatic const uint8_t LCD_SEQ\[\] = \{(.*?)\n\};\n", re.S)
FULL_SETUP = (  # Felucca 1.8.4, as Big Beat has shipped since Build 100
    "0100 000196 2800 000164 1100 000178 b2050c0c0c0033 b70156 bb0118 c0012c c20101 c3011f c40120 c6010f d002a6a1 "
    "e00ed00d140b0b073a44500813132d32 e10ed00d140b0b073a44500813132d32 360100 3a0155 e70100 5101ff 2100 1300")

vendor = (ROOT / "vendor/fm1/src/lcd.c").read_text()
own = (ROOT / "src/bb_lcd.inc").read_text()
assert own.startswith("/* BB-BOB's own copy")
own_body = own[own.index("*/\n") + 3:]
assert len(TABLE.findall(vendor)) == len(TABLE.findall(own_body)) == 1
assert TABLE.sub("", vendor) == TABLE.sub("", own_body), "bb_lcd.inc differs from the vendor driver outside LCD_SEQ"
table = re.sub(r"/\*.*?\*/", "", TABLE.search(own_body)[1], flags=re.S)
data = bytes(int(value, 0) for value in re.findall(r"0x[0-9A-Fa-f]+|\d+", table))
assert data == bytes.fromhex(FULL_SETUP), data.hex()
at = 0
while at < len(data):                       # every row is cmd, n, n bytes
    assert data[at + 1] <= 64
    at += 2 + data[at + 1]
assert at == len(data)
main = (ROOT / "src/fm1_base_main.inc").read_text()
assert '#include "bb_lcd.inc"' in main and "vendor/fm1/src/lcd.c" not in main
print("LCD setup passed: the full panel table, nothing else changed")
