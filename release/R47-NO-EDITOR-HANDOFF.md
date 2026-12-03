# BB-BOB R47 — no-editor candidate

3 December 2026. Private candidate; no FM-1 contact in this build session.

- Full package: `BB-BOB-r47-no-editor-candidate.fwsc` (SHA-256 `01f8872a3364466f5b1a7236bb9d893bc0633288f48ec9be75630988117c91ae`). Identity `FM-1_92361047`.
- Application: 563,356 bytes, SHA-256 `cc2e1a9a61abade72b97dabeb8e1e3ea659153f4cd220f4b4012c2865767c6d4`; 4,212 bytes smaller than R46. RAM headroom 5,924 bytes. The loader hash `08f51572507d23f812fc027e9c56edf1d8a26ab38f970afcb441f636575bb938` matches R46.
- The shared editor service and its source are removed. Unrecognized editor SysEx frames are drained, then the normal OTA identity handshake still works. Fifty songs, the show, sound and art banks, and the existing updater path remain in the package.
- `make test` passed with the R47 manifest and package. It includes the full loader rehearsal, permitted flash windows, bank verification, user-region preservation, OTA routing, fifty-song Dance Hall, and animation checks. See `R47-TEST.log`, `R47-BUILD.log`, `R47-CANDIDATE.json`, and `build/r47-no-editor/REPORT.json`.
- Public site source removed BB-BOB editor links and adapter in TexasRADIO/texas-radio-and-the-big-beat PR #787, merged to `release/bb1-site-brand-clarity`. The same cleanup was merged into the Compás 1.4 site branch via PR #788. The R37 public firmware and installer bytes were not altered.

Before a physical R47 install, coordinate the shared FM-1 slot, verify its current identity and independent recovery route, retain its return path, then run playback/timing and normal boot checks. This candidate is not hardware-qualified or publicly released. A site deployment has not been run; the old site workflow pins older BB1/Compás release assets and must not be dispatched merely to ship this cleanup.
