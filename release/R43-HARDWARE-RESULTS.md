# BB-BOB R43 hardware result — 2 December 2026

**R43 is not a release candidate.** The exact package installed and booted, but editor command delivery and audio deadlines still failed. Public R37 was not changed.

## Pin and return

- Package identity `FM-1_92361043`; SHA-256 `733f7afd784b6305cd09b3edfa100e1adec9277b154ad4dc569673cc34948670`.
- Starting unit identity was `FM-1_103101` on the sole `Big Beat FM1 MIDI` pair. The retained Build 101 package SHA-256 was `cd13ab3e0e63243ae0f5565bb3ac76654cea37dc91f6a7033b59adda9c02dd80`.
- The same local WebMIDI updater completed R43 install and verified boot identity. Base identity also reported R43 and the app hash. USB serial reported both timbre and art banks ready.
- After testing, STOP and MASTER zero were confirmed. The Build 101 package completed both updater stages. An independent read-only identity query returned `FM-1_103101` on one MIDI pair. This establishes a normal-boot return, not byte-exact full-flash restoration; R43 bank regions were not read back.
- The shared device lease was released after closing all MIDI links.

## Editor

A sequence of rapid texture transactions completed 25 commits. Transaction 26's COMMIT (message type `0x23`, sequence 79) got no reply. A read-only SETTLE reported revision 26 and `tx_open=1`, so the commit had not applied. ABORT acknowledged and a second SETTLE reported `tx_open=0`. No ambiguous command was resent. Base identity/telemetry and editor HELLO/SNAPSHOT remained responsive after the timeout. There was also one read-only telemetry timeout during timing; a logged retry succeeded. The missing command path is unresolved; it is not proven to be a crash or solely an editor handler defect.

## Muted timing

The physical MASTER was zero. The diagnostic R43 build used 128-frame halves and a 69,659-tick audio budget. Each completed window ran 180 seconds through any audio misses. Songs selected by the diagnostic preset are **not the same across modes**: Then used classic slot 16; Now and Funk used classic slot 2. This is a stress comparison, not a direct repeat of R42's 220 BPM run or a controlled Then-versus-Now sound-only comparison. Automatic song-end restarts are recorded in the JSON.

| Window | Audio over-budget | DMA misses | Peak ticks |
| --- | ---: | ---: | ---: |
| Then, screen active | 1 | 1 | 69,691 |
| Then, screen frozen | 0 | 0 | 68,902 |
| Now, screen active | 35 | 35 | 74,702 |
| Funk, screen active | 0 | 0 | 62,455 |

All 35 Now over-budget observations coincided with drawing; no no-draw observation missed. Eighteen coincided with LCD DMA. The frozen Then window had zero misses. The first active Then miss was 32 ticks over budget in end-of-half telemetry; the context sampler captured a 69,619-tick high point but not a first over-budget record. This exposes a diagnostic blind spot in the final bookkeeping interval. It also means this instrumented build may itself cause a borderline miss. The 35 Now misses exceed that effect by a wide margin.

No analogue audio capture was made, so the counters are timing evidence rather than a measured audible-distortion claim.

## Next build

An offline comparative `--ram-audio --peak-context` target build compiles and links: RAM render placement uses 12,332 bytes of RAMTEXT with 12,244 bytes free; application size 568,160 bytes, RAM headroom 4,372 bytes and pool headroom 30,328 bytes. It has not been installed. Next, make a clean non-diagnostic candidate using RAM audio and the R43 art lookup fix, then repeat the physical editor and matched timing qualification. Investigate the host/USB receive gap separately and preserve raw reply capture.

Detailed browser evidence: `R43-HARDWARE-RECORD.json`, SHA-256 `9fa28910940ad7d1a50486b30e2c0a6dfaff0d70a1dfc75451cf5272e4195b2c`.
