# R47 FM-1 session — full R47 installed; listening review pending

## Update at 13:21 UTC: restored, installed and tested

The old state below describes the failed shortened-package attempt, not the unit now. Joe entered the Mac administrator password locally. M-Flasher read the full 1 MiB flash twice; both reads matched SHA-256 `424abff361f53a25aff373a7470809cf8556f512188d667a1414cc2955dbc800`, and the chip CRC matched. The exact same FM-1 reported flash chip `0x856014`, unit ID `4150353336323716` and bootloader `m-bootloader 2.3-6bc8f45`.

M-Flasher installed the retained Big Beat Build 103 package `061685b3…` with the bootloader and out-of-package banks preserved. It reported 139 changed sectors only in `0x04000–0x8DFFF` and `0x91000–0x91FFF`, verified the write against chip CRC and restarted. The independent CoreMIDI identity probe then returned `FM-1_103103` at the same USB location `0x01100000`.

The corrected full 1 MiB BB-BOB R47 package `659534a2…` then installed through the ordinary USB updater from `FM-1_103103`. The updater completed and confirmed `FM-1_92361047`. The muted remote-PLAY test ran for 180 seconds; the selected tune ended naturally between the 120- and 150-second samples. Across the run the counters remained at zero over-budget audio halves and zero DMA misses. The final STOP left `playing=0` and `master=0`. A separate status query confirmed R47 identity, zero recorded fault, zero MIDI ingress drops and zero USB resets during playback (one reset at boot). Evidence: `R47-REMOTE-PLAY-HARDWARE.json` and `R47-POST-TEST-STATUS.json`.

The FM-1 is now running R47, stopped and muted. Visual and listening checks are pending Joe's reply. The shared lease remains held by PID 11793, and other product tasks remain off USB. Do not treat this as a public release qualification yet.

3 December 2026. The shared FM-1 lease is held by BB-BOB PID 11793. The exact unit is at USB location `0x01100000`. Compás and Big Beat have been told not to open transport while this session is active.

## Cause and present state

The first package selected for a muted timing test was the R47 **app-base packaging input**, SHA-256 `7cf9bec1b6019eb1379ae63882e934cf73d25dddbaf0129885c88b69a958d125`, with a `flash.bin` of `0x93000` bytes. It was paired with R47's full-bank loader. This was a release-preflight error: the loader expects a full 1 MiB image and separately writes app, timbre, voice/show and art ranges.

The starting runtime identity was `FM-1_103103` (Big Beat Build 103). The ordinary USB updater completed its application-side package check and handed off to `ota-FM-1_900`. The host first failed to recognize that loader because its fallback selected generic `MIDI` names while an SMK-37 was also connected. After exact manufacturer/model matching was added, the loader read the shortened package and reported `ERROR the device asked for 0xa0400+512, outside the package` (stderr from the native host; its stdout progress log is retained as `R47-REMOTE-PLAY-RESUME.log`, SHA-256 `559410700be58bb80d05026aef09b93c6688fad164b8c656634fa513237e49b4`). The loader's source shows it verifies the entire available image before its app write, then completes the app range `[0x4000,0x93000)` before requesting the first timbre sector. Thus `0x92fff` is the last possible app write address reached by control flow; the log does not identify which sectors actually differed or were programmed. The app range may have changed. The first timbre request failed before a bank erase or program; this is a source-based conclusion, not a fresh flash read.

The responsive FM-1 was then switched through its documented independent soft key to the chip ROM downloader. `M-Flasher find --board fm1` reported `usb:1-1`, and macOS `ioreg` reported `WL80UBOOT1.00` at the same physical location `0x01100000`. The unit is **still in ROM mode**. No timing test or remote PLAY has run on hardware.

The automatic approval review rejected proceeding with the full R47 bank write because the retained Build 103 package restores only the app, so an exact sound/art bank return was not yet demonstrated. That rejection was respected. The full R47 candidate SHA-256 is `659534a205fc5455ada4bd8716ab66ded3831fc5402621333e573ecfa038a700`; it has not been sent to the unit in this session. The embedded loader SHA-256 is `08f51572507d23f812fc027e9c56edf1d8a26ab38f970afcb441f636575bb938` in both the shortened and full candidate packages.

## Recovery evidence and next steps

The retained Build 103 return package is `Build-103-latest.fwsc`, SHA-256 `061685b37aad864971a428256d41fc9eda283494ed216f80d529ae255121315f`. It is app-only. M-Flasher is available and independently recognizes the ROM device, but a full-flash read requires macOS administrator authentication. Joe approved entering that password locally. A visible Terminal window is waiting at the `sudo` prompt for a read-only backup into `/private/tmp/bb-bob-r47-rom-backup-pass1`. No password is requested or stored in chat. The initial AppleScript authorization route failed with a macOS removable-volume access error; the visible Terminal route has not yet been authenticated.

After the backup starts: take two full reads, compare their size and SHA-256, preserve them on Orange Base, bind the return plan to the exact unit, then complete a proven recovery path and verify a normal runtime identity. Do not treat a boot identity alone as an exact flash return. Keep the lease until final state is verified; send the handback to Compás and Big Beat afterward. Compás reviewed its retained tools and found no qualified password-free ROM backup route for this exact device/location. Its old helper targets a different unit, uses incompatible app/loader assumptions, and its write path may touch boot-header sectors; it must not be used here.

## Prevention completed offline

The corrected R47 source adds a remote PLAY command (15, arg 1) that requires a preceding STOP/master-zero hold, normal boot, no active bank writer and stopped transport. The rebuilt target is 563,452 bytes; app SHA-256 `15c264ccff0fe1261b8ab611ff69e700ee83131aaaf39e70c83dac50a57ae2bd`. Full package verification and host regressions passed, including a remote PLAY protocol test. `tools/fm1_native_install.py` now rejects a shortened BB-BOB image **before USB contact**, and both base sidecars say `install_permitted: false`.
