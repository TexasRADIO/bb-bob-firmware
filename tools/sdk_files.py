#!/usr/bin/env python3
"""Recover the three JieLi SDK inputs a package needs from an earlier BB-BOB base package.

package_full_install_r117.py reads the boot loader, cfg_tool and EQ table from an
AC79 SDK checkout and pins their hashes. Every base package it wrote carries the
same bytes, so a computer without the SDK can package a build:

  python3 tools/sdk_files.py --base release/BB-BOB-r52-app-base.fwsc --output build/ac79-sdk
  AC79_SDK=build/ac79-sdk python3 tools/package_full_install_r117.py ...

The packager still checks the pinned hashes. Never contacts a device.
"""
import argparse
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "vendor/fm1/tools"))
import fm1pkg_make as pack
from embed_banks import unpack


def entry(data, at):
    """offset, size and name of the 32-byte directory entry at `at`"""
    _, offset, size = struct.unpack_from("<HII", data, at + 2)
    return offset, size, bytes(data[at + 16:at + 32]).split(b"\0", 1)[0].decode("latin-1")


def recover(flash):
    head = bytearray(flash[:0x4000])
    for at in range(0, 64, 32):
        pack.enc(head, at, 32)
    region = bytearray(flash[0x4000:])
    pack.sfc(region, 0, len(region), 0, pack.KEY)
    boot = entry(head, 32)
    block = entry(region, 0)[1]
    tool = entry(region, 64)
    eq = entry(region, block + 32)
    found = [("uboot.boot", flash, boot[0], boot),
             ("cfg_tool.bin", region, tool[0], tool),
             ("cfg/eq_cfg_hw.bin", region, block + eq[0], eq)]
    files = {}
    for name, data, at, (_, size, label) in found:
        if label != Path(name).name:
            raise ValueError(f"expected {name}, found {label!r}")
        files[name] = bytes(data[at:at + size])
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--base", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    for name, data in recover(unpack(args.base, any_revision=True)["flash.bin"]).items():
        path = args.output / "cpu/wl82/tools" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        print(len(data), path)


if __name__ == "__main__":
    main()
