#!/usr/bin/env python3
"""Muted, no-editor R49 USB playback/timing qualification. Own the shared lease externally."""
import json
import os
import sys
import time

import fm1_native_qualify as wire
from fm1_native_install import NativeBackend, ota

IDENTITY = "FM-1_92361049"
OUT = os.environ.get("BB_R49_QUAL_OUT", "release/R49-REMOTE-PLAY-HARDWARE.json")
wire.OUT = OUT
wire.record = {"schema": "bb-bob-r49-muted-play/v1", "started": time.time(), "identity_expected": IDENTITY,
               "events": [], "errors": [], "wire": []}


def event(name, **details):
    wire.event(name, **details)


def run():
    device = ota.Updater(NativeBackend()).find()
    if not device or device.id.text != IDENTITY:
        if device:
            device.link.close()
        raise RuntimeError("R49 identity absent or changed")
    link = device.link
    stop_confirmed = False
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
        restarts = 0
        while time.monotonic() - began < 180:
            time.sleep(min(10, max(0, 180 - (time.monotonic() - began))))
            sample = wire.telemetry(link)
            samples.append(sample)
            event("timing_sample", elapsed=round(time.monotonic() - began, 1), telemetry=sample)
            # Joe asked to keep recording even when the audio deadline is missed.
            # A tune can naturally end before 180 seconds; restart it promptly
            # so the observation does not become a long idle-only tail.
            if not sample["playing"] and time.monotonic() - began < 175:
                if sample["master"]:
                    raise RuntimeError("MASTER changed during the muted run")
                wire.base(link, 15, 1)
                restarts += 1
                event("song_restart", count=restarts, telemetry=wire.telemetry(link))
        wire.base(link, 2)
        final = wire.telemetry(link)
        event("complete", duration=round(time.monotonic() - began, 1), song_restarts=restarts, samples=samples, final=final,
              ingress=wire.stats(link))
        if final["playing"] or final["master"]:
            raise RuntimeError("final STOP did not mute the band")
        stop_confirmed = True
        event("final_stop", telemetry=final)
    finally:
        if not stop_confirmed:
            try:
                wire.base(link, 2)
                event("recovery_stop", telemetry=wire.telemetry(link))
            except Exception as exc:
                wire.record["errors"].append("recovery STOP: " + str(exc))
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
