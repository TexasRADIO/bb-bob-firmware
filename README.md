# BB-BOB R52

R52 is the current BB-BOB for the FM-1. The full package is `release/BB-BOB-r52-full.fwsc`. Keeps now survive
power-off and the last one can be undone, newer FM-1 screens get the setup they need, and the heaviest songs no longer
miss audio deadlines. Installing it clears any Keeps on the FM-1. See [the release notes](release/R52-RELEASE-NOTES.md),
[what changed and how it was checked](release/R52-CANDIDATE.md) and [the unit checks](docs/R52-TIMING-TEST.md).

It has run on an FM-1 with the original flash chip. A unit with the newer chip or screen has not been tried.

To rebuild it, unpack JieLi's Linux toolchain 20260730.1 (`JIELI_TOOLCHAIN` for Docker, or `/opt/jieli` with
`--inside` on Linux x86-64), then:

```sh
python3 tools/build_target.py --inside --base-machine --ram-audio --output-dir build/r52-saved-keeps \
  --frozen-cue-sha256 9eb481b61772b5f6e8397af6d8ea58bcf85b9ad36e697bfc0f2da31ff8101f9d
python3 tools/sdk_files.py --base release/BB-BOB-r52-app-base.fwsc --output build/host/ac79-sdk
AC79_SDK=build/host/ac79-sdk python3 tools/package_full_install_r117.py \
  --target build/r52-saved-keeps --output build/host/BB-BOB-r52-app-base.fwsc
make package BASE_PACKAGE=build/host/BB-BOB-r52-app-base.fwsc OUTPUT=build/host/BB-BOB-r52-full.fwsc
make test
```

The same steps on the R51 source give R51's published application and full package, byte for byte.

# Previous release: BB-BOB R51

R51 was the tested 50-song Dance Hall build for the FM-1. The full package is
`release/BB-BOB-r51-full.fwsc`; it contains the application, timbre bank,
show/voice bank and artwork bank. It installs directly on a supported FM-1
without BB1 as a prerequisite. The USB editor is not part of R51.

On 3 December 2026, R51 booted on the FM-1, its three banks reported ready,
and the full muted timing run recorded no audio deadline misses or DMA misses.
Joe listened and found the sound fine, accepted the video for this update, and
confirmed that the HOME/PLAY/FILL flashing was resolved. See
[the unit record](release/R51-UNIT-RESULT.md) and
[the release notes](release/R51-RELEASE-NOTES.md). R51 is published in the
[GitHub release](https://github.com/TexasRADIO/bb-bob-firmware/releases/tag/r51),
on the [BB-BOB website](https://thebigbeat.app/bb-bob/) and through its
[browser installer](https://thebigbeat.app/bb-bob/install/).

## Previous R41 work

Read [the stage correction](docs/R41-STAGE-PERSPECTIVE.md). R40 is preserved. Private review only; hardware timing remains pending.

# BB-BOB R40 clock-correction candidate

Read [the clock/flash/return findings](docs/R40-CLOCK-AND-RETURN.md). Private candidate; no device write. Public R37 and frozen R39 are unchanged.

# BB-BOB R39 native art candidate

Compiled development candidate; public release remains R37. Read [the build and verification notes](docs/R39-ART-CANDIDATE.md). New grandfather-clock artwork is omitted per Joe’s review.

# Historical R37 baseline notes

BB-BOB is a Western swing bandstand for the M-VAVE FM-1. Choose one of50 tunes, generate an original, cue the band and bring in acid bass and drum-machine beats with Then / Now.

## Install and play

- [Install BB-BOB](https://thebigbeat.app/bb-bob/install/)
- [Play in a browser](https://thebigbeat.app/bb-bob/)
- [Playing guide](https://thebigbeat.app/bb-bob/manual.html)
- [USB editor](https://thebigbeat.app/editor/?product=5&mode=midi)

The complete FWSC contains the application, timbre bank and art bank. It does not require BB1. Its product identity is FM-1_92361037.

## R37 repair

The R36 volume-polling bug kept the animated show hidden. Hardware and browser now share a polling handler that preserves the idle timer. During playback, the show appears after eight idle seconds and after2.5seconds following a band cue. The original50songs, embedded calls, sound engine, update loader and both banks are retained. Exact known FM-1 flash IDs from BB1's published support are recognized; unknown chips remain refused.

HOME opens Dance Hall; SEQ opens Play Keys. ALGORITHM moves Then/Now and LFO jumps between the ends. SEL opens BAND, where KNOB3 controls FUNK. The shared USB editor supports the current session and transport. Keeps remain temporary.

## Build and checks

Use PI32 toolchain20260730.1 and the pinned build container; see docs/R37-ANIMATION-REPAIR.md. The frozen cue header is retained at build/r37-complete/leon_pcm.h.

```sh
python3 tools/build_target.py --base-machine --output-dir build/r37-complete --frozen-cue-sha256 7d436dfdbaa7abf6d6c5028a011e2a41002360dbecd951de1ec20b1496215da6
make test
```

The target output must match release/RELEASE.json. Build the browser with Emscripten6.0.13 and tools/build_browser.py. Host checks cover the actual artwork bank, changing frames under continuous volume/input polling, cue handback, damaged-art refusal, editor and protected loader write ranges. These are not a physical-unit audio qualification.

## Licensing

Original firmware code is GPL-3.0-only. See LICENSE and LICENSING.md. Imported board code retains its upstream notices. Artwork, historical recordings, fonts and musical editions retain their separate rights.
