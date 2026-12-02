# BB-BOB R44 hardware result — 2 December 2026

**R44 clears this matched muted audio timing test, but it is not ready for public release.** A long editor transaction run still lost a command. The public R37 release and public installer were not changed.

## Exact package and return

- Installed package: `BB-BOB-r44-ram-audio-candidate.fwsc`, identity `FM-1_92361044`, SHA-256 `4b0e21dd877df5ad0acb3bb7113fa12b6082e8d171c468264eedf320793bdb79`.
- Starting FM-1 identity: `FM-1_103101` on the sole `Big Beat FM1 MIDI` USB pair. The retained return package SHA-256 was `cd13ab3e0e63243ae0f5565bb3ac76654cea37dc91f6a7033b59adda9c02dd80`. The unit's independent REC/OCT built-in recovery route had been documented and used previously.
- The normal two-stage WebMIDI updater installed R44. The application and base identity reported R44 and the expected app hash. Read-only USB serial reported `boot_timbre=1` and `boot_art=1`.
- After testing, STOP and MASTER zero were confirmed. The same updater returned Build 101, and a fresh independent identity query reported `FM-1_103101` on one input and one output. This verifies normal boot and the return identity; it does not establish a byte-exact full-flash return.
- All browser/MIDI links and the shared device lease were closed after return.

## Muted timing

The physical MASTER was zero. The clean build used the normal 128-frame half-buffer with a 69,659-tick budget. The timing script held the same default classic tune, 220 BPM and texture 100 across Then, Now and Funk. It enabled automatic calls, source solos and spoken calls. Each window ran for 180 seconds and continued through any misses. One automatic song-end restart occurred in each window. The test polled every ten seconds, with no telemetry timeouts.

| Window | Audio over-budget | DMA misses | Peak ticks | Margin to budget |
| --- | ---: | ---: | ---: | ---: |
| Then | 0 | 0 | 67,720 | 1,939 (2.8%) |
| Now | 0 | 0 | 67,311 | 2,348 (3.4%) |
| Funk | 0 | 0 | 52,005 | 17,654 (25.3%) |

This is a successful measured run on the unit. It does not prove every one of the 50 tunes, analogue sound quality, or every combination of live controls. The smallest margin is 2.8%, so other dense passages still warrant a targeted worst-case run before release. The 540-second run had zero audio or DMA misses and zero reported MIDI drops. Raw data: `R44-TIMING-RAW.json`, SHA-256 `997fc7b084ac8834613034fa1e3efbc0e0aeee7d6e41a227f88e4b5d8bddb05f`.

## Editor

The first rapid set of 40 texture transactions completed. In a further 100-transaction stress run, 65 commits completed and the next `BEGIN` (type `0x20`, sequence 197) timed out with **zero raw reply bytes**. A fresh read-only identity, telemetry, fault and editor snapshot still answered. `SETTLE` reported revision 106 with no open transaction, so the missing BEGIN had not applied. This is intermittent command delivery, not evidence of an application crash. The R43 missing COMMIT left a transaction open, so the two failures had different states. No ambiguous command was blindly resent.

The one-slot USB SysEx receive path in `vendor/fm1/src/usb.c` can discard a new frame while a previous one is pending. R43 released that slot before replying and stopped the OTA service consuming editor frames, but R44's long run shows this was not sufficient. A host/USB receive capture and a bounded queue or equivalent acknowledgment discipline are needed before declaring the editor reliable. The host should use `SETTLE` after a timeout to distinguish a lost command from a lost reply.

### Same-day repeat

A repeat install of the exact R44 package followed the first result. A 100-transaction run with a 10 ms pause after each reply passed. A further 500-transaction run with the same pause completed 134 transactions, then `COMMIT` sequence 406 timed out with no raw reply. `SETTLE` reported revision 235 and an open transaction, so that COMMIT had not applied; an acknowledged ABORT cleared it. The device remained responsive. This rules out a simple 10 ms host pause as a complete fix. Raw records: `R44-EDITOR-PACED-RAW.json` and `R44-EDITOR-PACED-REPEAT.json`. The normal updater returned Build 101, and a fresh independent identity query again reported `FM-1_103101`; raw return record: `R44-PACED-RETURN-RAW.json`. Neither repeat establishes byte-exact full-flash readback.

## Performance change and release gate

R44 places the audio renderer and helpers in RAMTEXT. The previous diagnostic R43 run showed screen-draw/XIP contention, including 35 Now misses. R44 uses 12,332 of the available 24,576 RAMTEXT bytes, leaving 12,244; general RAM headroom is 5,092 bytes and pool headroom is 30,328 bytes. The new art lookup is a binary search over validated IDs. The bank content, voice recordings, loader and updater are unchanged from R43. `make test` and the offline loader simulation passed before the hardware write; the latter exercised the application and three bank ranges and preserved the protected head, projects and presets.

Next release work: isolate and fix editor command loss; run a targeted dense-song audio test and listen on the unit; bind the next public installer to the exact candidate identity and package hash. Do not describe the R44 timing result as editor or full-release qualification. The installer must accept supported starting firmware without a BB1 prerequisite. Return evidence: `R44-RETURN-RAW.json`, SHA-256 `7a4f80be254b509a4fea7f24615744932b2200b625b441e9f446bdf829b66755`.
