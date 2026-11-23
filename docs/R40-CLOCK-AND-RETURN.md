# R40 clock correction and return preparation — 23 November 2026

R39 remains frozen. Its standalone clock sequence was omitted, but its Now studio backdrop still contained a grandfather clock. That omission claim was too broad. R40 removes the painted clock from the backdrop, too. Both the registered 240px input and the actual C-rendered Now frames were visually checked.

## What changed

Only the studio plate, its packed-art fingerprint, candidate identity and build documentation change in the firmware. The audio engine, frozen Option D calls, instrument source data, USB/updater implementation and loader source are byte-identical to R39. Bob's subtle cue gesture is unchanged. The 50 songs and original players remain.

- Identity: FM-1_92361040.
- Application: 564,776 B, same size as R39.
- Art bank 2: 119,722 B; 16,406 B remain in the show/voice slot after the existing instrument data.
- Original art bank: 81,920 B mirrored into pool RAM at boot.
- New art: read through the XIP flash window during drawing. It is NOT mirrored. The existing 30,328 B pool headroom cannot hold the new art plus the required reserve.
- Fixed RAM headroom: 5,092 B; RAMTEXT headroom: 21,688 B.

## Backup and return

The current public installer already captures two complete 1 MiB flash reads and checks them against the chip CRC, so it already backs up 0xB4000–0xDC000. Its planReturn algorithm restores the exact saved full image and binds it to the unit ID, JEDEC ID and backup SHA. A new backup format or a BB1 starting-firmware requirement is unnecessary.

The install plan was still pinned to R37 and two banks. `bench/install-plan.mjs` is a candidate-specific adaptation of that existing module: exact R40 app/bank pins and one added bank range. The copied upstream formats/unit/protocol/BB1 updater code is unchanged and hash-recorded in `bench/UPSTREAM.json`. The browser helper route now recognizes R39 and R40, using the unchanged existing helper packages and their original hashes. These are private qualification modules, not a replacement public installer or a claim of hardware acceptance.

Six offline tests pass (`node --test bench/return.test.mjs`): exact four-region install and full-image return on both supported flash geometries; all 40 sectors of the show/voice slot restored; two complete matching reads plus chip CRC; refusal of changed-unit or damaged-backup inputs; refusal of a damaged candidate or mismatched final read; helper selection for stock and both candidate identities without admitting unrelated models.

This proves the host plan and fixture behavior. No new unit was contacted, no real backup was captured, and no firmware was written. At the device session, capture and retain that exact unit's fresh backup before writing and confirm its recovery route. After boot, run the paired 180-second normal/frozen muted timing captures through timing misses, stop at the scheduled end, preserve evidence, and verify the return. Actual hardware timing and listening remain open.

## Builds and review

`make all test` and `make sanitize` pass. The matching WebAssembly module loads both art banks, exposes 50 songs and 103 calls, renders finite PCM and hands off to changing show frames. The new picture is shown by the native C frame capture, not a conceptual JavaScript animation. R37 public assets and the R39 immutable candidate remain unchanged.
