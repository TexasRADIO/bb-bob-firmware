# BB-BOB R46 native USB qualification — 2 December 2026

**Result:** R46 passed the on-unit editor replay and muted timing tests. It is a tested private firmware candidate. Do not call it a public release yet: the public editor host has not been shown to retry the exact timed-out request, and remote testing could not assess analogue sound or the screen.

## Exact package and recovery

- Full app plus timbre, voice/show and art banks: `BB-BOB-r46-editor-replay-candidate.fwsc`, SHA-256 `a66c48e3cc23c07637beedec0a8886df224e1340362b1ef3945e637f91e701c2`, identity `FM-1_92361046`. Application SHA-256 `a7101ec61b7f2234f798844bec36febe96da54a0ad097c8357bf80423ffd8d59`; loader `08f51572507d23f812fc027e9c56edf1d8a26ab38f970afcb441f636575bb938`, identical to R45.
- Intended writes: app `0x4000–0x93000`, timbres `0xA0000–0xB4000`, voice/show `0xB4000–0xDC000`, art `0xE8000–0xFC000`. The updater stages the RAM loader. Protected boot head and user projects/presets are outside these windows. The exact unit's independent REC/OCT recovery route and retained return package were checked before the write.
- Starting FM-1 identity `FM-1_92361045`, confirmed in a fresh native USB session. The ordinary two-stage USB-MIDI updater installed R46 and verified its rebooted identity; see `R46-NATIVE-INSTALL.log`.
- Retained return: Big Beat Build 101, package SHA-256 `cd13ab3e0e63243ae0f5565bb3ac76654cea37dc91f6a7033b59adda9c02dd80`. Normal USB return completed and a **separate** fresh session reported `FM-1_103101`; see `R46-NATIVE-RETURN.log` and `R46-NATIVE-RETURN-INFO.txt`. This is boot and identity verification, not byte-exact flash readback.

## Editor fix and test

R45 lost replies at both zero and 20 ms pacing, including a COMMIT whose application state was uncertain. R46 caches the last exact mutating request and its ACK/APPLIED reply before sending it. A host may retry the **same sequence and bytes** after a timeout, and the firmware resends the reply without performing the action or increasing the revision again. HELLO also marks the session connected before replying. The native host waits for bridge `MIDISend` acceptance and logs both directions with timestamps.

The R46 FM-1 completed **600 BEGIN/SET/COMMIT transactions**. Twenty-eight requests timed out once and succeeded on an exact retry (7 BEGIN, 12 SET, 9 COMMIT); no request needed a second retry. The final revision was 601 from initial revision 1, with no open transaction, no ingress drops or overlong frames, and no test errors. The hardware result therefore exercises natural reply loss as well as the replay guard. Source-level host test also simulates lost BEGIN, SET and COMMIT replies and checks single application. Evidence: `R46-EDITOR-QUALIFICATION.json` and `.log`, plus `R46-OFFLINE-TEST.log`.

The bridge's acceptance means CoreMIDI accepted the send call. It does not prove whether each original packet reached the FM-1 or where its missing acknowledgement was lost. The native test host has exact retry logic; the public shared editor host has **not** been verified against that contract. Until it is, the end-user editor reliability issue remains a release gate.

## Muted audio timing

Each mode used song selection 2 for 180 seconds with MASTER at zero, sampling telemetry every 30 seconds and continuing through any timing miss. All three finished with zero over-budget audio halves and zero DMA misses:

| Mode | Duration | Over-budget | DMA misses | Peak ticks |
| --- | ---: | ---: | ---: | ---: |
| Then | 180 s | 0 | 0 | 56,147 |
| Now | 180 s | 0 | 0 | 45,756 |
| Funk | 180 s | 0 | 0 | 43,809 |

The final STOP succeeded; last telemetry reported playback stopped and MASTER zero. Timing test used two exact editor retries, with no errors. Evidence: `R46-TIMING-QUALIFICATION.json` and `.log`.

## Release position

Package verification and full host regressions passed: 50 songs, show/navigation, bank damage refusal, loader range simulation and editor tests. Target app is 567,568 bytes with 5,512 bytes RAM and 12,244 bytes RAMTEXT headroom. Before a public release, run the actual shared editor host with bounded exact retries and SETTLE/ABORT behavior, then confirm audible output and screen on a unit. No public website or directory was changed during this qualification.
