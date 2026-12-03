# BB-BOB R48 show and LED candidate — 3 December 2026

## Status

R48 is built and checked offline. It has **not** been installed or tested on an FM-1. Joe reports that the shared unit is still running the R47 BB-BOB install; the generic `Felucca` USB label is not a firmware identity. Compás holds the shared device lease during this preparation. Public R37 and the installed R47 package are unchanged.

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

## Remaining physical check

After the Compás owner explicitly releases the shared lease, identify the unit through the ordinary updater, confirm its independent recovery gesture and the retained return path, then install this exact R48 package for a bounded timing/listening session. Check the crew and dancers on the 240 × 240 screen, and observe HOME, PLAY, FX and FILL LEDs through multiple bars. The host trace does not settle the reported physical HOME/PLAY flicker. Record the exact runtime identity and audio/USB counters before calling R48 qualified. No R48 write has been attempted in this handoff.
