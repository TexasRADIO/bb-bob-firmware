# R42 conductor cue candidate — 2 December 2026

R42 is a separate branch from sealed R41. It adds five live commands to the
shared editor's existing `CUE` (0x42) message: Fill (0), Break (1), Leon solo
(2), Theme (3), Ending (4). The firmware passes each action through the same
panel helper as the Dance Hall's physical cue keys. This keeps the musical
action, queued screen label and Bob's reaction aligned. Malformed requests,
unknown actions, disconnected sessions and requests during a parameter edit
transaction are rejected. The website editor controls are staged in draft
[PR 783](https://github.com/TexasRADIO/texas-radio-and-the-big-beat/pull/783),
visible only to an R42-or-newer BB-BOB connected over USB.

## Pinned package

- Identity: `FM-1_92361042` / `BB-BOB R42`.
- Complete FWSC: `release/BB-BOB-r42-conductor-candidate.fwsc`.
- FWSC SHA-256: `2f51b136a7f79a8a6faee5bf78e1a37d53b05fc97d29fb35a6dd4302317b8445`.
- App SHA-256: `92238c0d703daefcef03dd12814536e91b744b52a953508bb1d96b386f49a062`.
- Timbres, show/voice, artwork and RAM updater match the R41 bank/loader pins.
- Built app: 565,468 bytes; RAM headroom 5,092 bytes; pool headroom 30,328 bytes.

`release/R42-CANDIDATE.json` and `release/BB-BOB-r42-build-report.json` retain
the full source, app, loader and bank fingerprints. The build used the frozen
Option D cue header SHA-256
`9eb481b61772b5f6e8397af6d8ea58bcf85b9ad36e697bfc0f2da31ff8101f9d`.

## Checks completed

The target toolchain compiled and linked the app and RAM loader. The base
package passed independent decoding of its identity, app, loader, CRCs and
padding. The complete package passed `make test`, including the 50-song Dance
Hall, editor cues and rejection paths, MASTER polling, show animation,
native art, flash IDs, damaged-package refusal, all bank writes, protected
user/project windows and allowed write ranges. No device was contacted.

## Before release

Qualify the current FM-1 recovery and return route, install this exact package,
check boot and banks, perform the physical editor cue/transaction test and the
paired 180-second full-voice timing runs with the show active. Capture the
unexplained earlier editor sequence-7 timeout with raw reply type, sequence and
timing. Update the browser player and guide from this exact source before
publishing. The public installer identity repair is separately staged in
[PR 782](https://github.com/TexasRADIO/texas-radio-and-the-big-beat/pull/782).
