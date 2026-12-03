#!/usr/bin/env python3
"""Read R51's scan counters stopped and under muted playback; no flash writes."""
import fcntl
import glob
import json
import os
import pathlib
import select
import struct
import termios
import time

import fm1_native_qualify as wire
from fm1_native_install import NativeBackend, ota

IDENTITY = "FM-1_92361051"
OUT = pathlib.Path("release/R51-SCAN-PHYSICAL.json")
record = {"schema": "bb-bob-r51-scan-measure/v1", "expected_identity": IDENTITY,
          "started": time.time(), "events": [], "errors": []}


def save(name, **values):
    record["events"].append({"name": name, "at": time.time(), **values})
    OUT.write_text(json.dumps(record, indent=2) + "\n")


def midi(command):
    device = ota.Updater(NativeBackend()).find()
    if not device or device.id.text != IDENTITY:
        if device:
            device.link.close()
        raise RuntimeError("R51 identity absent or changed")
    try:
        if command == "stop":
            wire.base(device.link, 2)
        elif command == "play":
            wire.base(device.link, 8)
            wire.base(device.link, 15, 1)
        result = wire.telemetry(device.link)
        save("midi_" + command, telemetry=result)
        return result
    finally:
        device.link.close()


def scan():
    ports = glob.glob("/dev/cu.usbmodem*")
    if len(ports) != 1:
        raise RuntimeError("expected exactly one FM-1 USB serial port, found " + repr(ports))
    fd = os.open(ports[0], os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        mode = termios.tcgetattr(fd)
        mode[0] = mode[1] = mode[3] = 0
        mode[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        mode[4] = mode[5] = termios.B115200
        termios.tcsetattr(fd, termios.TCSANOW, mode)
        fcntl.ioctl(fd, termios.TIOCMBIS, struct.pack("I", termios.TIOCM_DTR))
        time.sleep(.2)
        try:
            while os.read(fd, 4096):
                pass
        except BlockingIOError:
            pass
        os.write(fd, b"bbscan\r\n")
        deadline = time.monotonic() + 3
        data = bytearray()
        while time.monotonic() < deadline:
            if select.select([fd], [], [], .2)[0]:
                try:
                    data.extend(os.read(fd, 4096))
                except BlockingIOError:
                    pass
                if b"gap7 " in data and data.endswith(b"\n"):
                    break
        raw = data.decode("ascii", "replace")
        fields = {}
        for line in raw.splitlines():
            parts = line.split()
            if len(parts) == 2 and parts[1].isdigit():
                fields[parts[0]] = int(parts[1])
        if fields.get("scan_rc") != 0 or not all(k in fields for k in
            ("scan_frames", "scan_ticks", "scan_gap_max", "scan_cost_max", "gap7")):
            raise RuntimeError("incomplete bbscan reply: " + repr(raw))
        save("scan", port=ports[0], counters=fields, raw=raw)
        return fields
    finally:
        os.close(fd)


def rate(a, b, seconds):
    return {k + "_per_s": round((b[k] - a[k]) / seconds, 1)
            for k in ("scan_frames", "scan_ticks")}


def main():
    stopped = False
    try:
        before = midi("stop")
        if before["playing"] or before["master"]:
            raise RuntimeError("initial STOP/MASTER-zero check failed")
        a = scan()
        t0 = time.monotonic()
        time.sleep(10)
        b = scan()
        save("stopped_rate", seconds=round(time.monotonic() - t0, 2), **rate(a, b, time.monotonic() - t0))
        playing = midi("play")
        if playing["playing"] != 1 or playing["master"]:
            raise RuntimeError("muted remote PLAY did not start")
        c = scan()
        t1 = time.monotonic()
        time.sleep(10)
        d = scan()
        save("playing_rate_1", seconds=round(time.monotonic() - t1, 2), **rate(c, d, time.monotonic() - t1))
        t2 = time.monotonic()
        time.sleep(10)
        e = scan()
        save("playing_rate_2", seconds=round(time.monotonic() - t2, 2), **rate(d, e, time.monotonic() - t2))
        final = midi("stop")
        if final["playing"] or final["master"]:
            raise RuntimeError("final STOP/MASTER-zero check failed")
        stopped = True
        save("complete", telemetry=final)
    finally:
        if not stopped:
            try:
                midi("stop")
            except Exception as exc:
                record["errors"].append("recovery STOP: " + str(exc))
                OUT.write_text(json.dumps(record, indent=2) + "\n")


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        record["errors"].append(str(exc))
        OUT.write_text(json.dumps(record, indent=2) + "\n")
        raise
