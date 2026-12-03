# BB-BOB R49 LED scan comparison — 3 December 2026

R49 is **not qualified for release**. It installed through the normal two-stage updater from R48 `FM-1_92361048` and independently booted as `FM-1_92361049` at the same USB location `0x01100000`. Post-boot `bbstat` reported `boot_timbre 1`, `boot_art 1`, `bank_held 0`.

Exact package: `BB-BOB-r49-led-scan-candidate.fwsc`, SHA-256 `6c631db9529d6d11ac505b6feff9ef23da541a2ed9a0cebbedd88177efb94ff9`. The audio engine object, show object, all three banks and loader are byte-identical to R48. The application adds two GPIO clears at audio-interrupt entry to blank a selected LED row during render preemption; target disassembly confirms they precede the render.

The muted 180-second observation restarted its song once after a natural ending. At completion the runtime reported 62,115 audio halves, peak 63,627 ticks, **zero over-budget halves and zero DMA misses**, USB state 3, no MIDI drops, STOP and MASTER zero. Joe observed HOME, PLAY and FILL flashing together during playback; they were steady when stopped. The R49 blanking change did **not** resolve this physical fault. The collective playback-only behavior points toward shared scan scheduling under audio load; that remains a hypothesis pending a measured scan rate.

The test's successful first STOP and telemetry read proved playback stopped. Its redundant second STOP timed out, and the recorder put that in `errors` despite exiting zero. A fresh normal-updater identity query succeeded afterward. The R49 test harness now skips the redundant command after an already-confirmed STOP; this harness change does not alter the installed package.

Evidence: `R49-INSTALL.log`, `R49-BANK-STATUS.txt`, `R49-REMOTE-PLAY-HARDWARE.json`, and the `R49-CANDIDATE.json` pin. R49 remains installed and stopped. The shared lease is still held while the LED diagnosis continues.
