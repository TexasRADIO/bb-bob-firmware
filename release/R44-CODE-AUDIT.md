# BB-BOB code audit and next-release decision — 2 December 2026

Scope: the private R43/R44 source and package, the local browser installer snapshot, host regression checks, and the R43/R44 physical FM-1 runs. Public R37 is a separate release. This is a focused audit of the paths that can block a next release, not a claim that every line or every song has been physically exercised.

## Changes already made

| Area | Change | Evidence | Status |
| --- | --- | --- | --- |
| Package identity | `identity.json`, generated application header, package manifest and package verifier agree on `FM-1_92361044`; verifier rejects a legacy BB1 identity in the application. | `make test` release verification, target boot identity, base identity and app hash. | Candidate correct; public installer still needs rebinding to the released candidate. |
| Audio deadline | Move the renderer and its helpers from XIP flash to RAMTEXT, leaving the audio ISR bridge in its existing protected call range. | R43 draw/XIP timing correlation; R44 three matched 180-second physical windows, zero misses. | Measured improvement; 2.8% smallest margin warrants a dense-song run. |
| Art lookup | Binary search of the validated sorted art IDs replaces a repeated linear lookup. | Host art/animation checks and R44 target build. | Complete in candidate. |
| Editor receive | Release a copied editor frame before replying; defer editor frames encountered by OTA service. | Host tests; 40 rapid physical transactions pass. | Insufficient: a later command still disappeared. |
| Malformed editor frame | A five-to-seven-byte editor-prefix frame no longer holds the shared SysEx slot forever. | New host regression on the R45 audit branch. | Offline fix only; not in R44 package. |

## Findings and priorities

1. **P0 — intermittent editor command loss.** The real USB SysEx parser has one 640-byte pending frame. It drops frames received while that slot is occupied. R44 timed out on a BEGIN after 65 successful commits in a second long stress run. The device kept responding to independent queries and SETTLE showed no open transaction. This does not isolate whether the missing frame was lost at the host, USB ingress, or the device's one-slot handoff. Add ingress/overflow counters and capture raw send/receive timing, then test a bounded queue or transport pacing against the same 100-transaction physical run. After any timeout, use SETTLE and an exact revision to decide whether a retry is safe. Do not silently replay a potentially applied COMMIT.
2. **P1 — narrow worst-case audio margin.** R44's Then peak is 1,939 ticks below a 69,659-tick budget. The full clean 540 seconds is strong evidence for this selected tune and settings; it is not a 50-tune worst-case bound. Run a controlled dense-song and live-cue mix before release, and listen at usable MASTER level. Retain a quiet counter run separately so analogue quality and deadline counters are not conflated.
3. **P1 — installer identity/version alignment.** R44's package and runtime identity agree, while the older direct-installer snapshot contains a legacy R29 payload alongside public R37 material. Current live-site bytes were not verified in this audit. Before publication, pin the public installer to the exact new package SHA-256, display that same build, check the updater accepts supported starting firmware without BB1, and run install/return simulation using that exact payload. The R44 firmware is standalone and does not require BB1.
4. **P1 — return evidence scope.** The R44 return independently verified normal Build 101 boot and USB identity. It did not read back every flash region byte-for-byte. The existing offline loader test protects the flash head, projects and presets, and writes only the application and three bank windows. Keep the distinction explicit in release claims.
5. **P2 — memory ceiling.** RAMTEXT uses 12,332 of 24,576 bytes; general RAM headroom is 5,092 bytes and pool headroom 30,328 bytes. A future screen or editor buffer must fit its own worst-case stack and USB load, not just link successfully. The current hardware timing record reports a stable stack watermark of 1,140 bytes in each window; that does not certify all interrupt combinations.
6. **P2 — Keeps are volatile by design.** The panel says “KEPT UNTIL POWER OFF.” Persistent Keeps would need a reserved flash range, atomic format and migration/return plan. Do not imply the current editor or firmware saves them across power cycles.

## Existing boundaries checked

- The package builder and verifier pin application identity, loader and all three banks; the loader simulation rejects damaged packages before erasing, preserves the protected head and user regions, and verifies written ranges.
- Two known flash IDs are admitted; unknown IDs are refused. Bank readiness is checked at boot, and damaged-bank host tests refuse bad art/voice content.
- The 50-song Dance Hall and show matrix, HOME/SEQ navigation, Then/Now/Funk, cue handback, 40 Hz MASTER polling, and the art renderer passed host regressions. These are not substitutes for the remaining physical listening and editor test.
- The current MIDI input path drains and counts incoming MIDI but does not route note-on/off into the band; a note-off performance fix from another FM-1 product would be inapplicable until BB-BOB adds MIDI note performance.
- R44's audio code change does not alter the locked songs, bank bytes, voice codec, loader or updater. No new musical feature was silently added.

## Release decision

**Hold public release.** R44 is an audio-timing-qualified private candidate, not a fully qualified release. The immediate development path is to diagnose and close editor ingress, run a dense-song/listening cycle, then generate the exact public installer and browser player from the same locked source and hash. Preserve R37 as the public baseline until those checks are complete.
