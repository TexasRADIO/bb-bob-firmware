#!/usr/bin/env python3
"""Run the existing two-stage FM-1 updater over native CoreMIDI, without rtmidi.

The updater protocol and package validation come from BB1's fm1_install.py.
This script replaces only its MIDI transport, because python-rtmidi crashes
on this host. Requires an externally held shared FM-1 lease.
"""
import argparse
import importlib.util
import json
import os
import queue
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BRIDGE = os.path.join(ROOT, "build", "host", "fm1-coremidi-bridge")
UPDATER = "/Volumes/Orange Base/Codex Workspaces/bb1-22-release-20261110/tools/fm1_install.py"
spec = importlib.util.spec_from_file_location("proven_updater", UPDATER)
ota = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ota)
# The installed system Python is 3.9, so avoid str.removeprefix from the
# unchanged upstream module when it resolves model names.
ota.model_of = lambda s: s.split("_")[0].replace("ota-", "", 1)


class NativeLink:
    def __init__(self, backend, in_name, out_name):
        self.backend, self.name = backend, in_name
        self.q = queue.Queue()
        self.tx_q = queue.Queue()
        self.proc = subprocess.Popen([BRIDGE, "link", in_name, out_name],
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE, bufsize=0)
        ready = self.proc.stdout.readline()
        if ready != b"READY\n":
            err = self.proc.stderr.read().decode("utf-8", "replace")
            raise RuntimeError("CoreMIDI link did not open: " + err)
        self.thread = threading.Thread(target=self._reader, daemon=True)
        self.thread.start()
        # The native CoreMIDI client can report an open port before the FM-1
        # is ready for its first outbound packet after re-enumeration.
        time.sleep(max(1.2, ota.DELAY["open"]))

    def _reader(self):
        for line in self.proc.stdout:
            if line.startswith(b"R"):
                try:
                    self.q.put(bytes.fromhex(line[1:].strip().decode("ascii")))
                except ValueError:
                    pass
            elif line == b"T\n":
                self.tx_q.put(True)

    @property
    def lost(self):
        return self.proc.poll() is not None or self.backend.pair() is None

    def send(self, pkt):
        if self.proc.poll() is not None:
            return False
        try:
            self.proc.stdin.write(b"S" + pkt.hex().encode("ascii") + b"\n")
            self.proc.stdin.flush()
            return self.tx_q.get(timeout=2)
        except (BrokenPipeError, OSError, queue.Empty):
            return False

    def read(self, timeout):
        try:
            return self.q.get(timeout=max(timeout, 0))
        except queue.Empty:
            return None

    def drain(self):
        while not self.q.empty():
            self.q.get_nowait()

    def close(self):
        if self.proc.poll() is None:
            try:
                self.proc.stdin.write(b"QUIT\n")
                self.proc.stdin.flush()
                self.proc.wait(timeout=2)
            except (BrokenPipeError, OSError, subprocess.TimeoutExpired):
                self.proc.kill()
                self.proc.wait(timeout=2)
        self.proc.stdin.close()
        self.proc.stdout.close()
        self.proc.stderr.close()


class NativeBackend:
    def inventory(self):
        try:
            return json.loads(subprocess.check_output([BRIDGE, "list"], timeout=8))
        except subprocess.TimeoutExpired:
            return {"inputs": [], "outputs": []}

    def pair(self):
        inv = self.inventory()
        ins = [e for e in inv["inputs"] if e["manufacturer"] == "Big Beat" and e["model"] == "FM-1"]
        outs = [e for e in inv["outputs"] if e["manufacturer"] == "Big Beat" and e["model"] == "FM-1"]
        if len(ins) == 1 and len(outs) == 1:
            return ins[0]["name"], outs[0]["name"]
        # The same unit re-enumerates as Felucca Update in its RAM loader.
        # The unchanged updater still authenticates its ota-FM-1 identity.
        ins = [e for e in inv["inputs"] if e["name"] in ("MIDI", "Felucca Update")]
        outs = [e for e in inv["outputs"] if e["name"] in ("MIDI", "Felucca Update")]
        return (ins[0]["name"], outs[0]["name"]) if len(ins) == 1 and len(outs) == 1 else None

    def input_names(self):
        return ["Big Beat FM-1 MIDI"] if self.pair() else []

    def output_names(self):
        return ["Big Beat FM-1 MIDI"] if self.pair() else []

    def open(self, in_name, out_name):
        pair = self.pair()
        if pair is None or in_name != "Big Beat FM-1 MIDI" or out_name != in_name:
            raise RuntimeError("exactly one Big Beat FM-1 USB pair is required")
        return NativeLink(self, *pair)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", nargs="?")
    parser.add_argument("--info", action="store_true")
    parser.add_argument("--expected-start")
    parser.add_argument("--expected-package-sha256")
    a = parser.parse_args()
    if a.info == bool(a.package):
        parser.error("give either --info or a package")
    if not os.path.exists(BRIDGE):
        parser.error("compiled CoreMIDI bridge missing")
    backend = NativeBackend()
    up = ota.Updater(backend)
    dev = up.find()
    if not dev:
        raise ota.not_found(up)
    print("DEVICE", dev.id.text, dev.name, flush=True)
    if a.info:
        dev.link.close()
        return 0
    import hashlib
    actual_hash = hashlib.sha256(open(a.package, "rb").read()).hexdigest()
    if actual_hash != a.expected_package_sha256:
        dev.link.close()
        raise RuntimeError("package SHA-256 mismatch")
    if dev.id.text != a.expected_start:
        dev.link.close()
        raise RuntimeError("starting identity mismatch")
    product, image = ota.load_package(a.package, False)
    print("PACKAGE", product, actual_hash, "logical bytes", len(image), flush=True)
    print("RECOVERY", "same-unit REC/OCT independent route; retained return package checked separately", flush=True)
    ota_product = up.install(dev, image, product, ota.Progress(sys.stdout))
    print("INSTALLED", ota_product, flush=True)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ota.InstallError, RuntimeError, subprocess.CalledProcessError) as e:
        print("ERROR", e, file=sys.stderr, flush=True)
        sys.exit(1)
