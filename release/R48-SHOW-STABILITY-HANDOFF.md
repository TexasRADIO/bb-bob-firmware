# BB-BOB R48 show and LED candidate — 3 December 2026

## Status

R48 is built and installed on the shared FM-1. Its normal USB updater transfer started from the independently checked Compás 1.4 EN identity `FM-1_92210004`; the unit now replies `FM-1_92361048` at USB location `0x01100000`. The generic `Felucca` USB product string is not a firmware identity. Public R37 is unchanged. R48 passed its muted playback observation and bank-readiness checks, but Joe reports that physical button flashing remains. R48 is not qualified for public release.

Full R48 candidate: `BB-BOB-r48-show-stability-candidate.fwsc`, 1,056,677 bytes, SHA-256 `272bb03b7f561d0a4d126cd53b0d6a6635fbd135c9ac8206e097d9a468e254bf`, runtime identity `FM-1_92361048`.

## Joe's on-unit observations and the fix

- The camera/director cutaway cleared the whole display to a flat mint field and returned before drawing the room or Bob. R48 removes that cutaway. The camera and director stay at the edges of the same wide shot as Bob and the band, with small beat-linked poses and no repeated entrance/exit travel.
- The R47 wide shot omitted Bob while the new art was active. R48 places the existing articulated Bob portrait at the left of the stage and shifts the three musicians to realistic chairs across the deck.
- Dancers drifted sideways on a free-running 125 ms timer, then jumped 11 pixels when it wrapped. R48 moves them only a few pixels on the musical six-step phrase, holding on the slow steps. No new art or sound bank is required.
- The FILL cue LED flashed on alternate audio ticks even when no cue was pending, and the FX button reflected the short-lived fill flag. R48 keeps both lit steadily while playable. Pending LEON/THEME/ENDING cues alone use a slower 1.4 s blink. HOME and PLAY already return steady values in the source and pass a host LED trace; their reported physical flashing remains to be checked on the unit rather than attributed to an unproven cause.

The room source PNGs are 240 × 240, but the registered bank stores the full room at 120 × 120. Drawing those bank frames at 2× is correct. The first offline render mistakenly tried 1×; this was caught and reversed before packaging.

## Offline evidence

- FM-1 target build passed with the same RAM audio placement, 128-frame halves and frozen cue input as R47. Application 563,232 bytes (124 bytes below R47); RAM headroom 5,924 bytes; pool headroom 29,020 bytes; RAM text headroom 12,244 bytes.
- `swing.o` is byte-identical to the R47 build. The loader, timbre bank, voice/show bank and artwork bank hashes also match R47. This candidate changes the show, LED behavior and identity, not the audio engine or samples.
- `make test` passed the 50-song Dance Hall, animation, bank, package loader, OTA route, USB queue and identity checks. The sanitized native-art render passed. The independent base FWSC verifier checked app, loader, all CRCs and padding; the full-package verifier checked identity and all three banks.
- Renderer captures from the real packed art: `r48-review/hall-00.png`, `r48-review/hall-01.png`, `r48-review/studio-00.png`, `r48-review/crew-in-room-00.png`, `r48-review/door-03.png`.

## Physical result, 3 December 2026

- The shared lease was explicitly handed over by Compás and Big Beat. The same-unit independent WL80 ROM recovery route and the retained compatible Compás 1.4 package were checked before writing. The normal updater wrote the exact R48 FWSC; no bootloader or protected head was intentionally written. The installed runtime reports `FM-1_92361048`.
- A 180-second muted observation completed with STOP at the end. The selected song played through 120 seconds and ended naturally before the 150-second sample; the last 30–60 seconds were stopped. Final telemetry: 62,051 audio halves including the stopped tail, peak 63,623 ticks, **zero over-budget halves, zero DMA misses**, USB state 3, no MIDI drops, playback stopped, MASTER zero. The full 30-second sample series and error-free transcript are in `R48-REMOTE-PLAY-HARDWARE.json`.
- The runtime's USB serial `bbstat` returned `bank_rc 0`, `boot_timbre 1`, `boot_art 1`, and `bank_held 0`, confirming both bank classes were accepted after boot.
- The test harness initially retained the R47 identity guard. It was corrected to R48 **before** physical playback. No incorrect-identity test was run.
- Joe viewed the R48 unit and reports the button flashing remains. The logical LED trace did not capture that physical fault. Listening was not performed in the muted timing run. R48 is not qualified for release. It was left installed and stopped after this test, pending the R49 LED scan diagnosis; there has been no restore.
