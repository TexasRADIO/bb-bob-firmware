# BB-BOB R51 physical result — 3 December 2026

R51 is a **hardware-tested release package**, not yet a public release. `BB-BOB-r51-full.fwsc` is byte-for-byte identical to the physically tested `BB-BOB-r51-priority-scan-candidate.fwsc`, SHA-256 `f6a693e63a9d8a4ccff9d7b0d7a9a968ef377ea0a199c373fd40021f1579d027`, identity `FM-1_92361051`. It contains the same timbre, voice/show and art banks as R50. The only runtime change is a 5 kHz matrix scanner at priority 4, with the audio interrupt at priority 3 and USB/TRS service at 1 kHz. The existing guard defers transport polling while audio is rendering.

The package passed the independent identity, loader, bank, app-hash and flash-range checks and the host suite before the ordinary two-stage USB install. It installed from R50 and independently booted as `FM-1_92361051` at USB location `0x01100000`. The banks read back as ready (`boot_timbre 1`, `boot_art 1`). The same unit's independent REC/OCT recovery route and the retained exact R50 package remain available; no return write was needed in this successful slot.

| State | Matrix ticks/s | Matrix frames/s |
| --- | ---: | ---: |
| R50 stopped | 9,239 | 839.9 |
| R50 playing | 4,137–4,175 | 376.1–379.5 |
| R51 stopped | 4,996 | 454.2 |
| R51 playing, window 1 | 4,997 | 454.2 |
| R51 playing, window 2 | 4,995 | 454.1 |

Joe visually reported the linked HOME/PLAY/FILL flashing **resolved** during the R51 muted run. The complete 180.2-second remote-play test recorded 18 timing samples and one natural song restart. Peak audio work was 65,530 ticks; **zero** over-budget halves, DMA misses and MIDI drops were reported. The USB connection stayed responsive; final STOP read `playing 0` and `master 0`. A fresh independent identity read confirmed R51 after the run. The test used MASTER zero, so it establishes timing and control behavior but does not establish audible sound quality. Public R37 was not changed.

Joe subsequently listened on the unit, said the sound was fine, and accepted the video for this release update. This is subjective listening and visual acceptance, separate from the muted timing result.

Evidence: `R51-INSTALL.log`, `R51-SCAN-PHYSICAL.json`, `R51-REMOTE-PLAY-HARDWARE.json`, `R51-BANK-STATUS.txt`, `R51-CANDIDATE.json`, and `build/r51-priority-scan-test.log`. The exact R50 return package is `BB-BOB-r50-scan-diagnostic.fwsc`, SHA-256 `b851f7aad9daad7c4bbee7e82d34d443418eef9c79969328fa867c3391c333a5`. The FM-1 was released after R51 testing and has since been handed to Compás for its own bounded slot; this document does not assert its present identity.
