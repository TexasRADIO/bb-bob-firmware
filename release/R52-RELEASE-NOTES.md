# BB-BOB R52

BB-BOB puts a 50-song Western swing bandstand in the FM-1. R52 keeps your saved Keeps when you switch off, lets you undo the last one, and fixes missed audio deadlines in the heaviest songs. The songs, calls, artwork and sound are the same as R51.

**Installing R52 clears any Keeps now on the FM-1.** So will any later firmware install.

## What changed since R51

- **Keeps stay after power-off.** A Keep stored while the band is stopped is saved within a second. One stored while the band plays is saved when you stop. Wait for KEEPS SAVED before switching off.
- **Undo the last Keep.** Press REC on the KEEPS page to put things back as they were. Press it again to bring the Keep back.
- **Heavy songs play without missed audio deadlines.** The first R52 test build, which had R51's sound engine, missed deadlines in five of seven heavy cases on an FM-1. This build missed none. A key now sounds about 3 ms later than in R51.
- **Newer FM-1 screens** get the full screen setup they need. Without it they can show washed-out colours or stay blank.
- **USB commands are no longer dropped.** R51 could occasionally miss a STOP or PLAY sent over USB.

## Installing

Use the full package, `BB-BOB-r52-full.fwsc`. It contains the application and the sound, voice and artwork banks. The [browser installer](https://thebigbeat.app/bb-bob/install/) and [player](https://thebigbeat.app/bb-bob/) are on the BB-BOB website.

## What was tested

This exact package ran on one FM-1 on 26 December 2026. Keeps came back after a real power-off, and undo, recall, sound and screen colours were right. Seven heavy-song cases, muted and 180 seconds each, had no missed audio deadlines. It then took a normal update to Big Beat 161.

**Not tested:** an FM-1 with the newer flash chip or the newer screen. Support for the chip was checked in an emulator only, and the screen's colours have not been seen.

Package SHA-256 `a0ff43244075a3f8e88c19beb372f7955ae345d82a42fc06a525651ffae86db5`, identity `FM-1_92361052`. Details are in [R52-CANDIDATE.md](https://github.com/TexasRADIO/bb-bob-firmware/blob/main/release/R52-CANDIDATE.md).

The newer-screen setup comes from Felucca 1.8.4 (GPL-3.0, Leo Kuroshita and foomatic).
