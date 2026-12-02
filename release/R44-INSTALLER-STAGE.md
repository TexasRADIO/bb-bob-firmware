# R44 private browser-installer stage

The staged files are at `/Volumes/Orange Base/Codex Working Cache/tmp/BB-BOB-NEXT-AUDIT-20261202/r44-site-stage/`. They are a local adaptation of the retained R37 browser installer, not the public website. `R44-INSTALLER-STAGE.patch` records its four text-file changes relative to the retained `site/` snapshot. The R44 firmware package is tracked separately in this release folder.

The stage pins `FM-1_92361044` and package SHA-256 `4b0e21dd877df5ad0acb3bb7113fa12b6082e8d171c468264eedf320793bdb79`. It writes:

| Flash range | Asset | SHA-256 |
| --- | --- | --- |
| Application `0x4000–0x93000` | R44 `.fwsc` application image | pinned by package and identity checks |
| Timbres `0xA0000–0xB4000` | `timbres.bank` | `37cef61ad3d458bfdcfddced93dea3bb41bc530dde6d49067fd35cea8320e4de` |
| Voice `0xB4000–0xDC000` | `voice.bank` | `7faccb9dc07358cc1fbdf3e0add3616af4402b30cdd51e05be35749dce0729a7` |
| Art `0xE8000–0xFC000` | `art.bank` | `05a66dee28cdc3d4ba4e5696236ee069b4473695803dd0d775e0224bb7c09403` |

This corrects the R37-era two-bank plan for the R44 content. The stage's tests use pinned official V15 and V16 packages and a retained BB1 2.0 package as offline starting images. Seven tests passed: exact install/return for each, mismatch and cross-unit refusal, interrupted-write return, and the V16 startup-erase refusal. Syntax and package/bank identity checks passed. These are offline simulations; no live-site deployment or real browser full-flash install occurred.

Before release, merge into the canonical website checkout, keep the existing upstream licence, replace the stage's private label, verify the actual public bytes and source link, and qualify any additional starting identities in the browser helper. The staged `custom` list does not yet include Big Beat Build 101. The editor command-loss blocker in `R44-HARDWARE-RESULTS.md` also remains open.
