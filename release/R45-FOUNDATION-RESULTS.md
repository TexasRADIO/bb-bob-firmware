# BB-BOB R45 foundation candidate — 2 December 2026

**Later hardware update:** the final package was installed and tested over native USB, then returned to Big Beat Build 101. Three muted timing windows passed; editor reliability did not. See `R45-NATIVE-HARDWARE-RESULTS.md` for the current decision. The earlier attempt below is retained as history.

## Decision

R45 is an **offline-built private candidate**, not a hardware-qualified or public release. It folds the applicable editor-ingress repair from `Shared-Firmware-Foundation-2026-12-02.zip` (attachment SHA-256 `d082280454fe92453d0eb3abc80ada119784ab3e40ae6157e965b5a30910c177`) into R44's measured RAM-audio build. Public R37 and its installer remain separate. The ZIP's F01–F17 matrix was reconciled in `R44-CODE-AUDIT.md`; an issue in another product was not assumed to exist in BB-BOB.

## Exact build

| Item | Pinned result |
| --- | --- |
| Full candidate | `BB-BOB-r45-editor-queue-candidate.fwsc`, SHA-256 `861f48e0da129fcf7360fcb1623a13a0ef2872451a3c63e0c0d3675232049326` |
| Runtime identity | `FM-1_92361045` |
| Application | 567,104 bytes, SHA-256 `5566d70df6ee3102d22d68bb0237f3bf8e2cd94a3445e02e6e8332e27fc9d5f3` |
| Loader | SHA-256 `08f51572507d23f812fc027e9c56edf1d8a26ab38f970afcb441f636575bb938`, byte-identical to R44 |
| Timbre / voice / art banks | Byte-identical to R44: `37cef61a…`, `7faccb9d…`, `05a66dee…` |
| RAM / pool / RAMTEXT headroom | 5,748 / 29,020 / 12,244 bytes after target link |

The full package carries the application plus all three banks. Its intended write windows are the application at `0x4000–0x93000`, timbres at `0xA0000–0xB4000`, voice/show art at `0xB4000–0xDC000`, and artwork at `0xE8000–0xFC000`; the ordinary updater stages its RAM loader. It does not write the protected boot head or user project/preset windows. The same-unit independent REC/OCT recovery route and retained Build 101 return package were available before the attempted hardware test.

## Changes and checks

- The application now has two bounded 640-byte SysEx receive slots instead of one. The imported vendor driver stays hash-pinned and is still compiled into the loader; the BB-BOB application adaptation lives in `src/bb_usb_app.inc` under the upstream GPL notice.
- A USB bus reset aborts only an unfinished receive; completed slots remain owned by the foreground reader, matching the pinned driver's behavior. This prevents the reset ISR from reusing a slot whose pointer is still in use.
- A read-only base command reports completed, dropped, overlong and queued SysEx frames. These counters can distinguish device ingress loss from a host or reply-path loss in the next stress run. A full queue drops a new frame without overwriting either pending frame.
- The editor rejects trailing bytes on HELLO, BEGIN, SET, COMMIT, PING, SNAPSHOT, SETTLE, PLAY, STOP and ABORT. The existing malformed-prefix slot-release fix is included.
- `make test` passed, including the 50-song Dance Hall/show regressions, editor transaction/length checks, queue order/capacity/drop checks, loader range simulation, damaged-bank refusal, and package verification. The compiled app and loader passed independent FWSC decode/CRC verification. The target build was rerun after final source comments; app and loader hashes remained identical.
- The R44 physical audio result remains the performance reference: three muted 180-second Then/Now/Funk windows at zero audio and DMA misses. R45's added queue has **not** had a physical timing run.

## Hardware attempt and remaining gate

The shared lease was acquired and the exact unit answered `FM-1_103101` on the sole `Big Beat FM1 MIDI` pair. The loopback WebMIDI browser began an R45 install action using a **pre-final** R45 package (SHA-256 `b8bbff64e536cc4dd464c99928edd088059bc42b4e5f0e1670173f92888c56e0`), then its browser session server exited and a restart timed out before a result was returned. No transfer was blindly retried. A separate CoreMIDI read-only identity query subsequently answered `FM-1_103101` on the same pair. This confirms normal Build 101 boot after the browser failure; it does not prove byte-exact flash contents or establish whether a transient update staging write occurred. A later desktop-control check reported that the Mac was locked; whether it was already locked when the browser exited was not established. Code review then found and fixed the bus-reset slot race, producing the **final candidate hash above**; that final package has never been on the unit. The browser session/server and shared lease were closed.

R45 still needs one controlled normal-updater install, exact identity/bank readiness check, repeated long editor transactions with ingress counters captured around any timeout, a dense-song timing and listening run, and a normal return/identity check. If a command times out, read SETTLE/revision before deciding whether a retry is safe. Keep the public installer on its separately pinned release until the candidate and all three banks have passed these gates and the browser page is rebound to this exact package hash.
