#!/usr/bin/env python3
"""Muted R52 heavy-song timing qualification over USB. Own the shared unit lease externally.

Loads each case with SELECT, plays it muted for 180 seconds and records the audio
timing counters. A missed deadline is recorded and the run goes on; the summary at
the end says which cases were clean. `--list` prints the cases without a unit.
See docs/R52-TIMING-TEST.md.
"""
import json
import os
import re
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IDENTITY = "FM-1_92361052"
OUT = os.environ.get("BB_R52_QUAL_OUT", "release/R52-HEAVY-TIMING.json")
SECONDS = 180
BUDGET_TICKS = 139319           # one 256-frame half at 24 MHz
SELECT = 16
# title, Now %, FUNK %: the heaviest of 50 songs by voices sounding at once in
# the host sweep, one from each part of the Then/Now range, then the boot song.
CASES = [
    ("Ida Red", 0, 0),
    ("Smith's Reel", 0, 0),
    ("Spanish Two Step", 25, 0),
    ("Ida Red", 50, 0),
    ("Take Me Back to Tulsa", 100, 0),
    ("Take Me Back to Tulsa", 100, 100),
    ("San Antonio Rose", 0, 0),
]


def song_slots():
    source = (ROOT / "build/classic_bank.h").read_text()
    titles = re.search(r"classic_titles\[\d+\]=\{(.*?)\};", source, re.S)[1]
    return {title: slot for slot, title in enumerate(re.findall(r'"((?:[^"\\]|\\.)*)"', titles))}


def plan():
    slots = song_slots()
    return [(f"{title}, Now {now}, FUNK {funk}", slots[title], now, funk) for title, now, funk in CASES]


def asked(attempt, tries=3):
    """Repeat a request that is safe to repeat: USB may lose a reply."""
    for left in range(tries - 1, -1, -1):
        try:
            return attempt()
        except RuntimeError as exc:
            if "USB reply timeout" not in str(exc) or not left:
                raise


def select(wire, link, slot, now, funk):
    packet = wire.BASE + [SELECT, slot, now, funk, 0xF7]
    reply = asked(lambda: wire.frame(link, packet, lambda p: len(p) >= 8 and list(p[:4]) == wire.BASE
                                     and p[4] == 0x7F and p[5] == SELECT))
    if reply[6] != 0:
        raise RuntimeError(f"SELECT refused for song {slot}")


def start(wire, link):
    """PLAY is refused while playing, so a lost reply is settled by asking whether it plays."""
    try:
        wire.base(link, 15, 1)
    except RuntimeError as exc:
        if "USB reply timeout" not in str(exc):
            raise
    state = asked(lambda: wire.telemetry(link))
    if state["playing"] != 1 or state["master"] != 0:
        raise RuntimeError("remote PLAY did not start muted playback")
    return state


def play_case(wire, link, name, slot, now, funk):
    asked(lambda: wire.base(link, 2))   # STOP, MASTER held at zero
    select(wire, link, slot, now, funk)
    asked(lambda: wire.base(link, 8))   # new measurement window
    began = time.monotonic()
    first = start(wire, link)
    wire.event("case_start", case=name, song=slot, telemetry=first)
    restarts = 0
    while time.monotonic() - began < SECONDS:
        time.sleep(min(10, max(0, SECONDS - (time.monotonic() - began))))
        sample = asked(lambda: wire.telemetry(link))
        wire.event("timing_sample", case=name, elapsed=round(time.monotonic() - began, 1), telemetry=sample)
        if sample["master"]:
            raise RuntimeError("MASTER changed during the muted run")
        # Short tunes end before 180 seconds: start again rather than time silence.
        if not sample["playing"] and time.monotonic() - began < SECONDS - 5:
            select(wire, link, slot, now, funk)
            start(wire, link)
            restarts += 1
    last = asked(lambda: wire.telemetry(link))
    asked(lambda: wire.base(link, 2))
    result = {"case": name, "song": slot, "now": now, "funk": funk, "restarts": restarts,
              **{key: last[key] for key in ("halves", "peak_ticks", "over_budget", "dma_misses", "midi_drops")},
              "peak_percent": round(100 * last["peak_ticks"] / BUDGET_TICKS, 1),
              "clean": not last["over_budget"] and not last["dma_misses"]}
    wire.event("case_result", **result)
    return result


def run(wire, backend, ota):
    device = ota.Updater(backend).find()
    if not device or device.id.text != IDENTITY:
        if device:
            device.link.close()
        raise RuntimeError("R52 identity absent or changed")
    link = device.link
    results = []
    try:
        asked(lambda: wire.base(link, 2))
        identity = asked(lambda: wire.base(link, 1))
        wire.event("boot", identity=device.id.text, app_identity=identity[5:-1].decode("ascii", "replace"),
                   telemetry=asked(lambda: wire.telemetry(link)))
        for case in plan():
            results.append(play_case(wire, link, *case))
    finally:
        wire.record["results"] = results
        try:
            asked(lambda: wire.base(link, 2))
            wire.event("final_stop", telemetry=asked(lambda: wire.telemetry(link)))
        except Exception as exc:
            wire.record["errors"].append("final STOP: " + str(exc))
            wire.persist()
        link.close()
    for row in results:
        print(("CLEAN " if row["clean"] else "MISSED"), f"{row['peak_percent']:5.1f}%", row["over_budget"], row["dma_misses"], row["case"])
    return results


def main():
    if sys.argv[1:] == ["--list"]:
        for name, slot, _, _ in plan():
            print(slot, name)
        return
    import fm1_native_qualify as wire
    from fm1_native_install import NativeBackend, ota
    wire.OUT = OUT
    wire.record = {"schema": "bb-bob-r52-heavy-timing/v1", "started": time.time(), "identity_expected": IDENTITY,
                   "budget_ticks": BUDGET_TICKS, "events": [], "errors": [], "wire": []}
    try:
        run(wire, NativeBackend(), ota)
    except Exception as exc:
        wire.record["errors"].append(str(exc))
        wire.persist()
        print("ERROR", exc, file=sys.stderr, flush=True)
        sys.exit(1)


if __name__ == "__main__":
    main()
