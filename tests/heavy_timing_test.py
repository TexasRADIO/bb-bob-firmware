#!/usr/bin/env python3
"""The R52 unit timing script against a pretend unit: song end, missed deadline, lost replies, final STOP."""
import contextlib
import io
import sys
import types
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fm1_native_r52_test as script

clock = [0.0]
script.time = types.SimpleNamespace(monotonic=lambda: clock[0], sleep=lambda s: clock.__setitem__(0, clock[0] + s), time=lambda: 0)
unit = {"playing": 0, "held": 0, "song": None, "end": 0, "misses": 0, "asked": 0, "log": []}
events = []


def lose_some():
    unit["asked"] += 1
    if unit["asked"] % 7 == 0:
        raise RuntimeError("USB reply timeout; sent=")


def playing():
    if unit["playing"] and clock[0] >= unit["end"]:
        unit["playing"] = 0
    return unit["playing"]


def base(link, cmd, arg=None):
    unit["log"].append(cmd)
    if cmd == 2:
        unit.update(playing=0, held=1)
    elif cmd == 8:
        unit["misses"] = 0
    elif cmd == 15:
        assert unit["held"] and unit["song"] and arg == 1
        if playing():
            raise RuntimeError("base command refused: 15")
        unit.update(playing=1, end=clock[0] + 100, misses=unit["misses"] + (unit["song"] == (5, 0, 0)))
    lose_some()
    return bytes([0xF0, 0x7D, 0x42, 0x42, cmd]) + b"BB-BOB R52" + b"\xf7"


def frame(link, packet, test, timeout=2):
    assert packet[4] == script.SELECT and packet[-1] == 0xF7 and unit["held"] and not playing()
    unit["song"] = tuple(packet[5:8])
    lose_some()
    reply = bytes([0xF0, 0x7D, 0x42, 0x42, 0x7F, script.SELECT, 0, 0xF7])
    assert test(reply)
    return reply


def telemetry(link):
    lose_some()
    return {"playing": playing(), "master": 0, "halves": 1, "peak_ticks": 60000, "over_budget": unit["misses"],
            "dma_misses": 0, "midi_drops": 0}


wire = types.SimpleNamespace(BASE=[0xF0, 0x7D, 0x42, 0x42], base=base, frame=frame, telemetry=telemetry,
                             record={"errors": []}, persist=lambda: None,
                             event=lambda name, **details: events.append((name, details)))
closed = []
device = types.SimpleNamespace(id=types.SimpleNamespace(text=script.IDENTITY), link=types.SimpleNamespace(close=lambda: closed.append(1)))
ota = types.SimpleNamespace(Updater=lambda backend: types.SimpleNamespace(find=lambda: device))

cases = script.plan()
assert len(cases) == 7 and all(slot < 128 for _, slot, _, _ in cases)
with contextlib.redirect_stdout(io.StringIO()):          # its table describes the pretend unit
    results = script.run(wire, None, ota)
assert [r["case"] for r in results] == [c[0] for c in cases]
assert all(r["restarts"] == 1 for r in results)                      # 100-second song, 180-second case
assert [r["clean"] for r in results] == [False] + [True] * 6          # the miss is recorded and the run goes on
assert not wire.record["errors"] and not unit["playing"] and closed and events[-1][0] == "final_stop"
device.id.text = "FM-1_92361051"
try:
    script.run(wire, None, ota)
    raise AssertionError("ran on the wrong firmware")
except RuntimeError as exc:
    assert "identity" in str(exc)
print("Heavy-song timing script passed: 7 cases, restarts, misses, lost replies and final STOP")
