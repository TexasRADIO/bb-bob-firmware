# BB-BOB R52 candidate

Built 25 December 2026. **Not run on a unit, not released.** Exact package: `BB-BOB-r52-full.fwsc`, hashes in
`R52-CANDIDATE.json`. R51 remains the current release.

## What changed since R51

- **Keeps survive power-off.** A Keep stored while the band is stopped is saved within a second; one stored while
  it plays is saved when it stops, because a flash write interrupts the audio. The screen says KEPT - SAVES WHEN
  YOU STOP, then KEEPS SAVED. If the write fails it says NOT SAVED - KEPT TILL POWER OFF.
- **Newer screens.** The full panel setup that Big Beat, BB1 and Compás already have, from Felucca 1.8.4
  (GPL-3.0, Leo Kuroshita and foomatic). Without it newer FM-1s can show washed-out colours or a blank screen.
  R51 already accepted the newer flash chip.
- **USB commands are no longer dropped.** The updater's check could swallow a BB-BOB command that arrived just
  after the main loop had looked for one: no effect, no reply. STOP and PLAY were affected. R51 lost 2 of 75
  requests in the emulator; R52 lost 0 of 222.
- **SELECT**, a USB command that loads a song and style while stopped and muted, for the timing test.

Songs, calls, artwork, the sound engine, the three banks and the update loader are unchanged.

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
- The loader is byte-identical to R51's. Rebuilding the R51 source here gives R51's published package exactly.
- Application 565,396 bytes of 581,564. RAM headroom 5,908 bytes (4,096 required).

## Heavy songs: an estimate, and a warning

The emulator's cycle-timed mode played each case for 69 seconds from the start. One audio half may take 69,659
ticks. On R51's own 180-second test the emulator read a peak of 62,857 where the unit read 65,530, so expect a
unit to be about 4% slower than this table.

| Song | Now | FUNK | Peak ticks | Of budget | Over budget | DMA misses |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ida Red | 50 | 0 | 73,236 | 105% | 8 | 8 |
| Take Me Back to Tulsa | 100 | 0 | 72,162 | 104% | 1 | 1 |
| Spanish Two Step | 25 | 0 | 70,076 | 101% | 1 | 1 |
| Ida Red | 0 | 0 | 68,104 | 98% | 0 | 0 |
| Smith's Reel | 0 | 0 | 66,864 | 96% | 0 | 0 |
| San Antonio Rose | 0 | 0 | 59,632 | 86% | 0 | 0 |
| Take Me Back to Tulsa | 100 | 100 | 58,560 | 84% | 0 | 0 |

A miss is one 2.9 ms buffer arriving late, which may be heard as a tick. The sound engine is the same as R51's,
so R51 very likely does this too; its unit test played only San Antonio Rose. The unit run in
`docs/R52-TIMING-TEST.md` settles it.
