# BB-BOB R52: checks on a unit

The first R52 package missed deadlines on a unit in five of these cases. The second (`ce276f4`) passed all seven on
25 December. The current one adds undo and a safer read of the Keeps. It passed check 2 on
26 December (Joe, by hand); check 1 is still to be run on it. Nothing here is a release step.

## 1. Heavy-song timing (about 22 minutes, muted)

R51 was timed on one song. R52 can be told which song and style to load (SysEx command `10 SELECT`), so the
exact release package can be timed on the heaviest ones. With R52 installed and the shared unit lease held:

```sh
python3 tools/fm1_native_r52_test.py --list   # the cases; no unit needed
python3 tools/fm1_native_r52_test.py          # writes release/R52-HEAVY-TIMING.json
```

| Song (slot) | Now | FUNK | Why |
| --- | ---: | ---: | --- |
| Ida Red (5) | 0 | 0 | longest at 17 voices of the 50 songs |
| Smith's Reel (56) | 0 | 0 | second at 17 voices at Then |
| Spanish Two Step (16) | 25 | 0 | longest at the 14-voice cap, just off Then |
| Ida Red (5) | 50 | 0 | cap at halfway, both sets of instruments |
| Take Me Back to Tulsa (2) | 100 | 0 | heaviest at full Now |
| Take Me Back to Tulsa (2) | 100 | 100 | heaviest with FUNK |
| San Antonio Rose (0) | 0 | 0 | R51's own test, for comparison (R51: peak 65,530 of 69,659 ticks) |

The cases come from playing all 50 songs at six style settings on a computer and counting voices, at the default
texture and at full texture; both give the same songs. Voice counts choose what to time. They are not timing;
`release/R52-CANDIDATE.md` has the unit result for the first package and emulator peaks for this one.

Each case plays 180 seconds with MASTER held at zero and restarts a song that ends early. A missed deadline is
recorded and the run continues. A case is clean when `over_budget` and `dma_misses` are both 0; one audio half is
139,319 ticks (69,659 in R51 and the first R52 package, whose halves were 128 frames, not 256). A Keep saved while the band is stopped counts one DMA miss, because the write masks interrupts; the
script starts a new window before every case, so that does not reach the results.

## 2. Keeps survive power-off (two minutes)

1. Choose a song, change the tempo, press SAVE twice. Within a second the screen says KEEPS SAVED.
2. HOME, PLAY. While it plays press SAVE, turn to slot 2, press SAVE. The screen says KEPT - SAVES WHEN YOU STOP.
3. HOME, PLAY to stop. The screen says KEEPS SAVED. Switch the power off and on.
4. SAVE shows slots 1 and 2 as KEPT. REC says LAST KEEP UNDONE and empties slot 2; REC again brings it back. PLAY
   recalls the first with its tempo.

Listen at step 3: the write silences the output for a moment, half a second after the last sound.
