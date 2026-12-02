#!/usr/bin/env python3
"""R45 on-unit editor and muted timing qualification over native USB-MIDI."""
import json
import struct
import sys
import time

from fm1_native_install import NativeBackend, ota

BASE = [0xF0, 0x7D, 0x42, 0x42]
ED = [0xF0, 0x00, 0x22, 0x24, 0x35, 0x05]
NAMES = ["uptime_ms", "halves", "peak_ticks", "over_budget", "dma_misses", "entry_peak", "mask_peak",
         "user_stack", "irq_stack", "usb_resets", "usb_rx", "usb_tx", "usb_state", "boot", "playing",
         "master", "midi_usb_in", "midi_trs_in", "midi_drops", "epoch", "epoch_ms"]
OUT = "release/R45-NATIVE-QUALIFICATION.json"
record = {"started": time.time(), "identity_expected": "FM-1_92361045", "events": [], "errors": []}
seq = 1


def persist():
    with open(OUT, "w") as f:
        json.dump(record, f, indent=2)


def frame(link, packet, test, timeout=2):
    if not link.send(bytes(packet)):
        raise RuntimeError("USB send failed: " + test)
    deadline = time.monotonic() + timeout
    seen = []
    while time.monotonic() < deadline:
        p = link.read(deadline - time.monotonic())
        if p is None:
            break
        seen.append(p.hex())
        if test(p):
            return p
    raise RuntimeError("USB reply timeout; sent=" + bytes(packet).hex() + " seen=" + repr(seen[-3:]))


def base(link, cmd, arg=None):
    pkt = BASE + [cmd] + ([] if arg is None else [arg]) + [0xF7]
    expected = 0x7F if cmd in (2, 4, 5, 6, 8, 11, 13) else cmd
    reply = frame(link, pkt, lambda p: len(p) >= 6 and list(p[:4]) == BASE[0:4]
                  and p[4] == expected and (expected != 0x7F or p[5] == cmd))
    if expected == 0x7F and (len(reply) < 8 or reply[6] != 0):
        raise RuntimeError("base command refused: " + str(cmd))
    return reply


def words(reply):
    raw = ota.unpack7(reply[5:-1])
    if len(raw) % 4:
        raise RuntimeError("bad word reply length")
    return list(struct.unpack("<" + "I" * (len(raw) // 4), raw))


def telemetry(link):
    vals = words(base(link, 3))
    if len(vals) != len(NAMES):
        raise RuntimeError("telemetry word count mismatch")
    return dict(zip(NAMES, vals))


def stats(link):
    vals = words(base(link, 14))
    if len(vals) != 4:
        raise RuntimeError("R45 ingress word count mismatch")
    return dict(zip(("completed", "dropped", "overlong", "queued"), vals))


def ed(link, typ, body=(), timeout=2):
    global seq
    s = seq
    seq += 1
    packet = ED + [typ, (s >> 7) & 127, s & 127] + list(body) + [0xF7]
    reply = frame(link, packet, lambda p: len(p) >= 10 and list(p[:6]) == ED
                  and p[7:9] == bytes([(s >> 7) & 127, s & 127]), timeout)
    return reply


def ed_result(link, typ, body=(), expected=0x30):
    reply = ed(link, typ, body)
    if reply[6] != expected:
        raise RuntimeError("editor rejected " + hex(typ) + ": " + reply.hex())
    return reply


def e14(n):
    return [(n >> 7) & 127, n & 127]


def settle(link):
    reply = ed_result(link, 0x73, expected=0x74)
    value = 0
    for b in reply[9:14]:
        value = (value << 7) | b
    return {"revision": value, "open": reply[14]}


def transaction(link, domain, field, value, tx):
    ed_result(link, 0x20, [0, 0, 0, 0, domain] + e14(tx))
    ed_result(link, 0x21, [domain, 0] + e14(field) + e14(value), 0x34)
    reply = ed_result(link, 0x23, e14(tx))
    if reply[9] != 1:
        raise RuntimeError("editor COMMIT result unexpected: " + reply.hex())


def event(name, **kwargs):
    record["events"].append({"at": time.time(), "name": name, **kwargs})
    persist()
    print(name, kwargs, flush=True)


def run():
    backend = NativeBackend()
    dev = ota.Updater(backend).find()
    if not dev or dev.id.text != record["identity_expected"]:
        if dev:
            dev.link.close()
        raise RuntimeError("R45 identity absent or changed")
    link = dev.link
    try:
        base(link, 2)  # STOP, hold master at zero
        ident = base(link, 1)
        event("boot", identity=dev.id.text, app_identity=ident[5:-1].decode("ascii", "replace"),
              telemetry=telemetry(link), ingress=stats(link))
        hello = ed_result(link, 0x01, [0], 0x02)
        # R45 sends HELLO_REPLY immediately before setting connected=1.
        # Let the device finish that foreground pass before BEGIN.
        time.sleep(0.05)
        state = settle(link)
        if state["open"]:
            event("stale_transaction", state=state)
            ed_result(link, 0x24)
            time.sleep(0.05)
            state = settle(link)
            if state["open"]:
                raise RuntimeError("ABORT did not clear stale editor transaction")
        event("editor_hello", reply=hello.hex(), settle=state)
        snap = ed_result(link, 0x10, expected=0x11)
        event("snapshot", first_chunk=snap.hex())
        time.sleep(0.05)

        before = stats(link)
        editor_error = None
        max_stress = 0 if "--timing-only" in sys.argv else 600
        for i in range(1, max_stress + 1):
            try:
                transaction(link, 7, 0x2002, 55 if i % 2 else 56, i)
            except Exception as exc:
                editor_error = {"transaction": i, "error": str(exc), "settle": settle(link), "ingress": stats(link)}
                if editor_error["settle"]["open"]:
                    editor_error["abort"] = ed_result(link, 0x24).hex()
                event("editor_failure", **editor_error)
                break
            if i in (100, 300, 600):
                event("editor_checkpoint", transaction=i, settle=settle(link), ingress=stats(link))
            time.sleep(0.01)
        event("editor_result", completed=max_stress if editor_error is None else editor_error["transaction"] - 1,
              ingress_before=before, ingress_after=stats(link), error=editor_error)

        # Three muted 180-second windows. Keep recording counters even after a
        # miss, as Joe requested for the previous timing series.
        for mode, modern, funk, song in (("then", 0, 0, 2), ("now", 100, 0, 2),
                                         ("funk", 100, 100, 2)):
            base(link, 2)
            tx = 1000 + (0 if mode == "then" else 10 if mode == "now" else 20)
            transaction(link, 0x20, 0x2101, song, tx)
            transaction(link, 0x22, 0x2220, modern, tx + 1)
            transaction(link, 0x22, 0x2221, funk, tx + 2)
            base(link, 8)
            ed_result(link, 0x40)
            start = time.monotonic()
            samples = []
            while time.monotonic() - start < 180:
                time.sleep(min(30, 180 - (time.monotonic() - start)))
                samples.append(telemetry(link))
                event("timing_sample", mode=mode, elapsed=round(time.monotonic() - start, 1),
                      telemetry=samples[-1])
            ed_result(link, 0x41)
            base(link, 2)
            event("timing_window", mode=mode, song= song, samples=samples, final=telemetry(link))
        event("complete", ingress=stats(link), telemetry=telemetry(link))
    finally:
        try:
            base(link, 2)
            event("final_stop", telemetry=telemetry(link))
        except Exception as exc:
            record["errors"].append("final STOP: " + str(exc))
            persist()
        link.close()


if __name__ == "__main__":
    try:
        run()
    except Exception as exc:
        record["errors"].append(str(exc))
        persist()
        print("ERROR", exc, file=sys.stderr, flush=True)
        sys.exit(1)
