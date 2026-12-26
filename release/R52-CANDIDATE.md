# BB-BOB R52 candidate

Built 25 December 2026. **Not released.** Joe checked this package by hand on an FM-1 on 26 December: Keeps came
back after a real power-off, undo and recall worked, and the sound, the save and the screen colours were right. Codex
timed it on the same unit the same day: no misses in the seven heavy cases, and a normal return to the standard Big
Beat 161 package. That unit has the original flash chip, so the newer chip and newer screens have not been tried. Exact package: `BB-BOB-r52-full.fwsc`, hashes in
`R52-CANDIDATE.json`. R51 remains the current release.

## What changed since R51

- **Keeps survive power-off.** A Keep stored while the band is stopped is saved within a second; one stored while
  it plays is saved when it stops, because a flash write interrupts the audio. The screen says KEPT - SAVES WHEN
  YOU STOP, then KEEPS SAVED. If the write fails it says NOT SAVED - KEPT TILL POWER OFF.
- **Undo the last Keep.** REC on the KEEPS page puts the Keeps back as they were before the last one; pressing it
  again takes the undo back. It works after a restart too. REC still makes a new tune on every other page.
- **Saved Keeps are safe from a failed read.** A failed flash read is tried again. If the Keeps still cannot be read
  at boot, they are left alone and new ones last until power off, instead of being saved over the old ones.
- **Newer screens.** The full panel setup that Big Beat, BB1 and Compás already have, from Felucca 1.8.4
  (GPL-3.0, Leo Kuroshita and foomatic). Without it newer FM-1s can show washed-out colours or a blank screen.
  R51 already accepted the newer flash chip.
- **USB commands are no longer dropped.** The updater's check could swallow a BB-BOB command that arrived just
  after the main loop had looked for one: no effect, no reply. STOP and PLAY were affected. R51 lost 2 of 75
  requests in the emulator; R52 lost 0 of 222.
- **Heavy songs no longer miss audio deadlines** (confirmed on a unit, muted, with the package before this one). The audio half is 256 frames
  instead of 128, so a burst of notes has twice as long to be worked out, and the renderer does the same arithmetic
  with fewer memory reads, branches and divisions. The sound is identical, sample for sample. A key press sounds
  about 3 ms later than in R51.
- **SELECT**, a USB command that loads a song and style while stopped and muted, for the timing test.

Songs, calls, artwork, the sound itself, the three banks and the update loader are unchanged.

## Where Keeps are stored

In the last 16 KB of BB-BOB's own show/voice slot (`0xD8000`-`0xDC000`), which the bank leaves blank. No other
firmware's saved data is touched. Each save is a new checksummed record; the previous one stays readable until the
new one is complete. **Installing or updating firmware rewrites that slot, so it clears the Keeps.** Keeping them
across an update needs a change to the update loader, which R52 deliberately leaves as tested.

## Checks on the computer

- `make test` passes, including 2,432 simulated power cuts during a save with no Keep lost, damaged and foreign
  data, and the shipped voice bank still validating with Keeps stored behind it.
- In the FM-1 emulator (joakimeriksson/fm1-emu 80943d6) the full package boots, saves, restarts and recalls Keeps
  on both flash chips. The emulator does not show whether a newer panel's colours are right.
- Failed and garbled reads, and undo before and after a restart, are part of the same test.
- R52 and Big Beat 160 accept each other's standard packages: both apps' update code and both loaders, run on a
  computer against a simulated flash. R52 also accepts Telegram 101 FM-1 857, Compás 1.4 and BB1 2.4.
- The loader is byte-identical to R51's. Rebuilding the R51 source here gives R51's published package exactly.
- The sound is unchanged: every song at six style settings (300 runs of 20 seconds, with keys played in 50 of them)
  gives the same output, bit for bit, before and after the renderer change, and `tests/half_size_test.c` checks 200
  runs at 128 and 256 frames.
- Application 565,936 bytes of 581,564. RAM headroom 8,784 bytes (4,096 required).

## Heavy songs

The first R52 package (`910c64f`, SHA-256 `937475993e71…`, 128-frame halves) ran on a unit on 25 December, 180
seconds a case. Five of seven cases missed deadlines. Its sound engine was R51's, so R51 very likely does the same.
The emulator had played the same package for 69 seconds a case.

| Song | Now | FUNK | Unit peak | Unit misses | Emulator peak |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ida Red | 50 | 0 | 72,448 | 1,552 | 73,236 |
| Ida Red | 0 | 0 | 71,242 | 57 | 68,104 |
| Take Me Back to Tulsa | 100 | 0 | 72,506 | 27 | 72,162 |
| Spanish Two Step | 25 | 0 | 69,964 | 3 | 70,076 |
| Smith's Reel | 0 | 0 | 70,161 | 1 | 66,864 |
| Take Me Back to Tulsa | 100 | 100 | 59,932 | 0 | 58,560 |
| San Antonio Rose | 0 | 0 | 65,412 | 0 | 59,632 |

The deadline was 69,659 ticks. The emulator found the right songs and came within about 1% on three of the peaks, but it
read up to 9% low on the others and showed far fewer misses. Its figures are not a pass.

The second package (`ce276f4`, SHA-256 `0b527e221c63bc7feacbfbe93b0085a98fc658ca29d3c2fdbb1c478247e662be`) has the
longer halves, a deadline of 139,319 ticks, and the same sound engine as this one. Codex timed it on the same unit on 25 December, muted, 180
seconds a case, with no misses and no MIDI drops. The emulator peaks are from 69 seconds a case.

| Song | Now | FUNK | Unit peak | Of deadline | Unit misses | Emulator peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ida Red | 50 | 0 | 136,180 | 97.7% | 0 | 131,662 |
| Take Me Back to Tulsa | 100 | 0 | 129,988 | 93.3% | 0 | 125,752 |
| Smith's Reel | 0 | 0 | 127,556 | 91.6% | 0 | 116,901 |
| Ida Red | 0 | 0 | 133,694 | 96.0% | 0 | 121,167 |
| Spanish Two Step | 25 | 0 | 121,001 | 86.9% | 0 | 111,175 |
| Take Me Back to Tulsa | 100 | 100 | 108,860 | 78.1% | 0 | 107,293 |
| San Antonio Rose | 0 | 0 | 121,988 | 87.6% | 0 | 110,256 |

Ida Red at both settings and Tulsa at full Now were also played through to the end of the song, with the same peaks
and no misses. Ida Red at 25% and 75% Now peaked at 131,663 and 131,333. The margin at
Ida Red halfway to Now is small (2.3%), so any later change to the sound engine needs this unit test again
(`docs/R52-TIMING-TEST.md`).

This package ran the same test on the same unit on 26 December, 180 seconds a case, with no misses and no MIDI drops:

| Song | Now | FUNK | Unit peak | Of deadline |
| --- | ---: | ---: | ---: | ---: |
| Ida Red | 50 | 0 | 136,177 | 97.7% |
| Take Me Back to Tulsa | 100 | 0 | 130,120 | 93.4% |
| Smith's Reel | 0 | 0 | 127,553 | 91.6% |
| Ida Red | 0 | 0 | 133,724 | 96.0% |
| Spanish Two Step | 25 | 0 | 121,005 | 86.9% |
| Take Me Back to Tulsa | 100 | 100 | 108,821 | 78.1% |
| San Antonio Rose | 0 | 0 | 121,984 | 87.6% |
