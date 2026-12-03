#!/usr/bin/env python3
"""Muted, no-editor R48 USB playback/timing qualification. Own the shared lease externally."""
import json
import os
import sys
import time

import fm1_native_qualify as wire
from fm1_native_install import NativeBackend, ota

IDENTITY = "FM-1_92361048"
OUT = os.environ.get("BB_R48_QUAL_OUT", "release/R48-REMOTE-PLAY-HARDWARE.json")
wire.OUT = OUT
wire.record = {"schema": "bb-bob-r48-muted-play/v1", "started": time.time(), "identity_expected": IDENTITY,
               "events": [], "errors": [], "wire": []}


def event(name, **details):
    wire.event(name, **details)


def run():
    device = ota.Updater(NativeBackend()).find()
    if not device or device.id.text != IDENTITY:
        if device:
            device.link.close()
        raise RuntimeError("R48 identity absent or changed")
    link = device.link
    try:
        wire.base(link, 2)  # STOP and latch MASTER zero before any remote start.
        event("boot", identity=device.id.text, app_identity=wire.base(link, 1)[5:-1].decode("ascii", "replace"),
              telemetry=wire.telemetry(link), ingress=wire.stats(link))
        stopped = wire.telemetry(link)
        if stopped["playing"] or stopped["master"]:
            raise RuntimeError("STOP did not leave the band muted")
        wire.base(link, 8)
        wire.base(link, 15, 1)
        started = wire.telemetry(link)
        event("remote_play", telemetry=started)
        if started["playing"] != 1 or started["master"] != 0:
            raise RuntimeError("remote PLAY did not start muted playback")
        began = time.monotonic()
        samples = []
        while time.monotonic() - began < 180:
            time.sleep(min(30, max(0, 180 - (time.monotonic() - began))))
            sample = wire.telemetry(link)
            samples.append(sample)
            event("timing_sample", elapsed=round(time.monotonic() - began, 1), telemetry=sample)
            # Joe asked to keep recording even when the audio deadline is missed.
        wire.base(link, 2)
        final = wire.telemetry(link)
        event("complete", duration=round(time.monotonic() - began, 1), samples=samples, final=final,
              ingress=wire.stats(link))
        if final["playing"] or final["master"]:
            raise RuntimeError("final STOP did not mute the band")
    finally:
        try:
            wire.base(link, 2)
            event("final_stop", telemetry=wire.telemetry(link))
        except Exception as exc:
            wire.record["errors"].append("final STOP: " + str(exc))
            wire.persist()
        link.close()


if __name__ == "__main__":
    try:
        run()
    except Exception as exc:
        wire.record["errors"].append(str(exc))
        wire.persist()
        print("ERROR", exc, file=sys.stderr, flush=True)
        sys.exit(1)
