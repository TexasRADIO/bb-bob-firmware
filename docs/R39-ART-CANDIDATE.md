# R39 native art candidate — 22 November 2026

Joe approved seven WORLD-01 scene directions and omitted WORLD05, the new grandfather-clock concept. He reported that the conceptual browser pass looked static and asked for the actual package and build. This candidate is compiled for FM-1 and WebAssembly, but has not been installed or timed on a unit. R37 remains the public release.

## Native changes

The clean dance hall, entrance, studio and late ballroom are stored as 120×120 scenic plates drawn at 2×. Foreground characters keep their finer registered frames. Bob has a cue/hold/settle sequence (four slots, three unique pictures); Leon has four hand positions; the couple has four distinct foot poses timed quick–quick–slow–slow. Camera and manager layers enter the picture after it starts, and receive their own brief cut. The doorway opens on the first visible playback, and the existing curtain closes on STOP. Original R37 musicians, three poses each, remain in art bank 1; other soloists retain their existing close-ups. New clock artwork is not packed.

The R38 sound changes are included: the approved B/Option D calls and exact archtop/drum PCM moved to the show/voice bank. Split-band synthesis is excluded. The WebAssembly candidate uses the same embedded Option D calls rather than overriding them with the larger browser-only recordings bank.

## Bank and memory

- App: 564,776 bytes; 16,788 bytes below the image bound.
- Fixed RAM headroom: 5,092 bytes, including the existing minimum 4 KiB reserve checked by the build.
- Pool headroom: 30,328 bytes. No extra art mirror or framebuffer is allocated.
- RAMTEXT headroom: 21,688 bytes.
- Show/voice slot: 0xB4000–0xDC000, 163,840 bytes.
- Existing header/instrument prefix: 27,712 bytes, unchanged from R38.
- Native art: 119,302 bytes; free after art: 16,826 bytes.

The art is a CRC-pinned BBANIM1 envelope appended after the existing BBVB instrument bytes. It has 26 registered RLE5 images/patches with shared palettes per motion group. Bob/Leon patches redraw their base first; all other motion layers are transparent. The decoder validates lengths, row sums, palette bounds, IDs, references and CRC before publishing a pointer. Drawing reads art bank 2 through flash; physical audio and screen timing still require measurement.

## Reproduce

The four supplied R38 patches were applied without conflicts to public R37 source e457c45. The vendor manifest records the old hashes and the supplied loader-window patch; unrelated vendor files are untouched.

```
python3 tools/identity.py
python3 tools/voice_bank.py --output build/r39-final
JIELI_TOOLCHAIN=/path/to/jieli-linux-toolchains-20260730.1 python3 tools/build_target.py --base-machine --output-dir build/r39-final --frozen-cue-sha256 9eb481b61772b5f6e8397af6d8ea58bcf85b9ad36e697bfc0f2da31ff8101f9d
AC79_SDK=/path/to/ac79-sdk python3 tools/package_full_install_r117.py --target build/r39-final --output release/BB-BOB-r39-app-base-final.fwsc
cp build/r39-final/voice.bank release/voice.bank
cp build/r39-final/loader.bin release/BB-BOB-r39-loader.bin
make package
make all test
make sanitize
```

Packagers refuse to overwrite a file. Keep prebuilt artifacts or use a fresh output name when reproducing. Repacking the art from assets/art2/frames requires Pillow 13.0.0 and tools/pack_art2.py. Its registered PNGs and encoded art2.bin are retained, so normal target compilation needs no image-generation service or Pillow.

Build the browser with Emscripten 6.0.13 and tools/build_browser.py. The host compiler must use Python >=3.10, the installed SDK configuration and its locked runtime modules. Native C frame captures come from tests/art2_test.c; the GIFs are encodings of those actual frame buffers, not replays of the conceptual JavaScript renderer.

## Validation and limits

Two target builds reproduce app, loader and complete bank byte-for-byte. Package app/loader extraction and bank hashes pass. The supplied loader's fake-flash tests pass with the extra bank populated and protected project/preset windows unchanged. Art tests refuse corrupt/truncated banks, show four distinct foot pictures and a crew entrance, and pass AddressSanitizer/UBSan. The real C display passes continuous-input/MASTER polling and animation checks across all 50 songs plus generated Then/Now/Funk. Sixty seconds of banked versus embedded instrument audio compare byte-for-byte. The Chrome worker loads all banks, 50 songs and 103 calls, renders finite audio and hands the screen to changing show frames.

No USB or hardware access occurred. Before any unit installation, prepare a backup/return covering the added 0xB4000–0xDC000 range and confirm the device's existing recovery route. The current public R37 installer is not replaced by this candidate, and the new range must be represented in its backup/return plan before a release. Unit timing and listening remain untested for R39.
