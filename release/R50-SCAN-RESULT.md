# BB-BOB R50 LED scan diagnosis — 3 December 2026

R50 is a **diagnostic only**, not a release. Exact full package SHA-256 `b851f7aad9daad7c4bbee7e82d34d443418eef9c79969328fa867c3391c333a5`; runtime `FM-1_92361050`. It installed from R49 through the normal updater, independently booted with that identity at USB location `0x01100000`, and its timbre/art banks reported ready after boot. Its only functional addition to R49 is a read-only `bbscan` serial command exposing the existing matrix scan counters.

The first combined measurement script stopped the unit but lost one MIDI telemetry reply; its recovery STOP succeeded. A later physical PLAY press overlapped a remote start, making that 30-second sample mixed. Both attempts are retained in the logs and **excluded** from the clean comparison.

The clean stopped window lasted 10.226 s: **9,239 scan ticks/s** and **839.9 matrix frames/s**. Under a separately verified MASTER-zero remote PLAY, two consecutive ten-second windows measured **4,136.6** and **4,174.9 scan ticks/s**, or **376.1** and **379.5 frames/s**. Each playing window had about 3,200 tick gaps of 1.2–2.4 ms. The final STOP read back `playing 0`, `master 0`, `over_budget 0`, `dma_misses 0`.

This establishes playback-dependent scan starvation on the unit and explains why HOME, PLAY and FILL flash together despite steady logical LED values. It does not establish that display drawing or art causes it; the audio renderer outranks the shared scan/USB interrupt in R50. The next bounded candidate will compare a 5 kHz scan at higher priority, with USB/TRS service at 1 kHz, against this measured baseline. It must pass audio timing, USB reachability and physical lamp inspection before acceptance.

Primary evidence: `R50-SCAN-STOPPED.json`, `R50-SCAN-PLAYING-CLEAN.json`, `R50-FINAL-STOP.json`, `R50-BANK-STATUS.txt`, `R50-INSTALL.log`. R50 remains installed and stopped while the shared lease is held for the next comparison.
