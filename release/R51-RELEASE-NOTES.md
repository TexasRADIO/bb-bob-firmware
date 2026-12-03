# BB-BOB R51 — Dance Hall release update

BB-BOB puts a 50-song Western swing bandstand in the FM-1. Choose a tune or generate one, call on Leon for a steel break, cue the band, and move from Then to Now. The full install includes the application, timbre bank, Bob's voice and show bank, and artwork bank.

## What changed since R37

- Expanded the stage show with the Dance Hall scenes, dancers, band and camera crew. The show responds to song sections and band cues.
- Kept Bob and the crew in the same room during the cutaway and corrected the awkward stage placement seen in the R47 review.
- Stabilized the FM-1 button scanner during playback. HOME, PLAY and FILL no longer flash together erratically in Joe's R51 unit review.
- Retained remote PLAY for qualification and normal control use. The USB editor is not included in this update.
- Kept the 50-song set, recorded calls, Then/Now, FUNK and the three matched sound/show/art banks.

## Qualification

The exact full package is `BB-BOB-r51-full.fwsc` (SHA-256 `f6a693e63a9d8a4ccff9d7b0d7a9a968ef377ea0a199c373fd40021f1579d027`, identity `FM-1_92361051`). It is byte-for-byte the R51 package installed on the test FM-1. The unit booted with banks ready. A 180.2-second muted playback run recorded zero audio deadline overruns, DMA misses and MIDI drops. Joe subsequently listened and accepted the sound and video for this update. See `R51-UNIT-RESULT.md` for the measured details and limits.

## Release coordination

The [site installer](https://thebigbeat.app/bb-bob/install/) and [browser player](https://thebigbeat.app/bb-bob/) now use this identity and the three matching banks. The [GitHub release](https://github.com/TexasRADIO/bb-bob-firmware/releases/tag/r51) contains the same full package. The website deployment checked 12 installer assets and 61 player files by SHA-256 after publication, and confirmed BB1, Compás and Elite installer pages remained unchanged.
