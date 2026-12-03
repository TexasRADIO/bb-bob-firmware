#!/usr/bin/env python3
"""Enter the FM-1's independent ROM downloader from a confirmed update loader."""
from fm1_native_install import NativeBackend, ota

SOFT_DOWNLOAD = bytes.fromhex("f02224357df7")


def main():
    device = ota.Updater(NativeBackend()).find()
    if not device:
        raise RuntimeError("the exact FM-1 updater is not present")
    try:
        if device.id.text != "ota-FM-1_900":
            raise RuntimeError("refusing ROM transition from " + device.id.text)
        print("FROM", device.id.text, device.name, flush=True)
        if not device.link.send(SOFT_DOWNLOAD):
            raise RuntimeError("ROM request was not accepted by CoreMIDI")
        print("ROM_REQUEST_ACCEPTED", flush=True)
    finally:
        device.link.close()


if __name__ == "__main__":
    main()
