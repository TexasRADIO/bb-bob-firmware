# R47 FM-1 session — incomplete install and recovery in progress

3 December 2026. The shared FM-1 lease is held by BB-BOB PID 11793. The exact unit is at USB location `0x01100000`. Compás and Big Beat have been told not to open transport while this session is active.

## Cause and present state

The first package selected for a muted timing test was the R47 **app-base packaging input**, SHA-256 `7cf9bec1b6019eb1379ae63882e934cf73d25dddbaf0129885c88b69a958d125`, with a `flash.bin` of `0x93000` bytes. It was paired with R47's full-bank loader. This was a release-preflight error: the loader expects a full 1 MiB image and separately writes app, timbre, voice/show and art ranges.

The starting runtime identity was `FM-1_103103` (Big Beat Build 103). The ordinary USB updater completed its application-side package check and handed off to `ota-FM-1_900`. The host first failed to recognize that loader because its fallback selected generic `MIDI` names while an SMK-37 was also connected. After exact manufacturer/model matching was added, the loader read the shortened package and reported a request at `0xA0400+512` outside it. The loader's source shows it verifies the entire available image before its app write, then writes the app range before requesting the first timbre sector. The app range may therefore have changed. The first timbre request failed before a bank erase or program; this is a source-based conclusion, not a fresh flash read.

The responsive FM-1 was then switched through its documented independent soft key to the chip ROM downloader. `M-Flasher find --board fm1` reported `usb:1-1`, and macOS `ioreg` reported `WL80UBOOT1.00` at the same physical location `0x01100000`. The unit is **still in ROM mode**. No timing test or remote PLAY has run on hardware.

The automatic approval review rejected proceeding with the full R47 bank write because the retained Build 103 package restores only the app, so an exact sound/art bank return was not yet demonstrated. That rejection was respected. The full R47 candidate SHA-256 is `659534a205fc5455ada4bd8716ab66ded3831fc5402621333e573ecfa038a700`; it has not been sent to the unit in this session.

## Recovery evidence and next steps

The retained Build 103 return package is `Build-103-latest.fwsc`, SHA-256 `061685b37aad864971a428256d41fc9eda283494ed216f80d529ae255121315f`. It is app-only. M-Flasher is available and independently recognizes the ROM device, but a full-flash read requires macOS administrator authentication. Joe approved entering that password locally. A visible Terminal window is waiting at the `sudo` prompt for a read-only backup into `/private/tmp/bb-bob-r47-rom-backup-pass1`. No password is requested or stored in chat. The initial AppleScript authorization route failed with a macOS removable-volume access error; the visible Terminal route has not yet been authenticated.

After the backup starts: take two full reads, compare their size and SHA-256, preserve them on Orange Base, bind the return plan to the exact unit, then complete a proven recovery path and verify a normal runtime identity. Do not treat a boot identity alone as an exact flash return. Keep the lease until final state is verified; send the handback to Compás and Big Beat afterward.

## Prevention completed offline

The corrected R47 source adds a remote PLAY command (15, arg 1) that requires a preceding STOP/master-zero hold, normal boot, no active bank writer and stopped transport. The rebuilt target is 563,452 bytes; app SHA-256 `15c264ccff0fe1261b8ab611ff69e700ee83131aaaf39e70c83dac50a57ae2bd`. Full package verification and host regressions passed, including a remote PLAY protocol test. `tools/fm1_native_install.py` now rejects a shortened BB-BOB image **before USB contact**, and both base sidecars say `install_permitted: false`.
