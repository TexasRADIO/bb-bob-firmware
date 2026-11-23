// Reuse M-Flasher's pinned decoder, sector comparison and package builder.
import {
  AppStatus, BOOT_AREA, FLASH_SIZE, SECTOR, appFilesStatus, crc32,
  packageFlash, packageImage, parsePackage, sha256Hex,
} from "./upstream/formats.js";
import { CHIP_KEY, FM1, analyse, planRestore } from "./upstream/unit.js";

const bankRanges = [[0xa0000, 0xb4000], [0xb4000, 0xdc000], [0xe8000, 0xfc000]];
const installRanges = [[BOOT_AREA, 0x93000], ...bankRanges];
const factoryStart = 0xff000;
// The locked app's ota_boot_cleanup erases [0xe0000, 0xe5000) if
// either header is occupied. On stock V16 this overlaps sequence storage.
const bootCleanupHeaders = [[0xe0000, 0xe0004], [0xe4f00, 0xe4f08]];
const bootCleanupRange = [0xe0000, 0xe5000];
const locked = ["a31ccba851cef354111a927088da79048698c05afc3caf23cc1f9e244afa6483", "37cef61ad3d458bfdcfddced93dea3bb41bc530dde6d49067fd35cea8320e4de", "7faccb9dc07358cc1fbdf3e0add3616af4402b30cdd51e05be35749dce0729a7", "05a66dee28cdc3d4ba4e5696236ee069b4473695803dd0d775e0224bb7c09403"];
const equal = (a, b) => a.length === b.length && a.every((byte, i) => byte === b[i]);

function requireCondition(condition, message) {
  if (!condition) throw new Error(message);
}

function checkDevice(info) {
  requireCondition(info?.protocol === 1 && info.capacity === FLASH_SIZE &&
    info.key === CHIP_KEY && [FM1.flashId, ...FM1.otherFlash].includes(info.jedec) &&
    /^(?!0{16}|f{16})[a-f0-9]{16}$/.test(info.unitId),
  "The flash helper did not report a supported FM-1 with a usable unit identity.");
}

export async function capture(unit, onProgress = () => {}) {
  const info = await unit.info();
  checkDevice(info);
  const first = await unit.readAll(info.capacity, (done, total) => onProgress(1, done, total));
  const second = await unit.readAll(info.capacity, (done, total) => onProgress(2, done, total));
  requireCondition(first.length === info.capacity && equal(first, second),
    "The two complete flash reads differ. No install image was prepared.");
  requireCondition(await unit.check(0, info.capacity) === crc32(first),
    "The saved flash does not match the chip's checksum.");
  const again = await unit.info();
  checkDevice(again);
  requireCondition(again.unitId === info.unitId && again.jedec === info.jedec,
    "The FM-1 changed during backup.");
  return { info, bytes: first, sha256: await sha256Hex(first) };
}

async function checkedSession(snapshot, allowInterrupted = false) {
  const { info, bytes, sha256 } = snapshot;
  checkDevice(info);
  requireCondition(bytes.length === FLASH_SIZE && await sha256Hex(bytes) === sha256,
    "The full-flash backup hash does not match.");
  const analysis = analyse(bytes, info.jedec, info.key);
  requireCondition(analysis.board === FM1 && (allowInterrupted || analysis.appStatus === AppStatus.OK) &&
    ["stock", "open"].includes(analysis.bootloaderKind), "The backup is not a recognized bootable FM-1.");
  return { flash: bytes, analysis, key: info.key, unitId: info.unitId };
}

function compile(plan, allowed, current) {
  requireCondition(plan.sectors.every((offset) => allowed.some(([start, end]) =>
    offset >= start && offset + SECTOR <= end)), "The plan would change a protected sector.");
  requireCondition(appFilesStatus(plan.target, CHIP_KEY) === AppStatus.OK, "The planned app failed verification.");
  return {
    ...plan,
    // The upstream MIDI writer always cycles the first application sector.
    // A no-change plan must never be sent to that writer.
    image: plan.sectors.length ? packageImage(plan.target, Math.max(plan.size, BOOT_AREA + SECTOR)) : null,
    before: current.sha256,
    unitId: current.info.unitId,
  };
}

export async function planInstall(snapshot, app, banks, { allowStartupCleanup = false } = {}) {
  const session = await checkedSession(snapshot);
  const cleanup = bootCleanupHeaders.some(([start, end]) =>
    session.flash.subarray(start, end).some((byte) => byte !== 0xff));
  requireCondition(!cleanup || allowStartupCleanup,
  "BB-BOB's startup cleanup would erase data on this unit. No firmware was written.");
  requireCondition(banks.length === 3 &&
    banks.every((bank, i) => bank.length === bankRanges[i][1] - bankRanges[i][0]) &&
    (await Promise.all([app, ...banks].map(sha256Hex))).every((digest, i) => digest === locked[i]),
  "BB-BOB's firmware or bank hash does not match the release.");
  const pkg = parsePackage(app);
  const image = packageFlash(pkg);
  requireCondition(pkg.identity === "FM-1_92361041" && image.length === FLASH_SIZE,
    "BB-BOB's application does not fit the release flash window.");
  // The complete release carries empty space between its app and banks.
  // Preserve the owner's data there rather than copying those filler bytes.
  const target = session.flash.slice();
  target.set(image.subarray(BOOT_AREA, installRanges[0][1]), BOOT_AREA);
  for (const [index, [start]] of bankRanges.entries()) target.set(banks[index], start);
  // Replace the area the locked app would otherwise erase at boot. The
  // direct installer has already asked the owner to consent and saves
  // the captured bytes before it sends this plan.
  if (cleanup) target.fill(0xff, ...bootCleanupRange);
  // Use the upstream raw-image planner to detect all actual differences.
  const plan = planRestore(session, target, session.unitId);
  requireCondition(equal(plan.target, target), "The writer cannot reproduce the planned target.");
  return compile(plan, cleanup ? [...installRanges, bootCleanupRange] : installRanges, snapshot);
}

export async function planReturn(current, saved) {
  const [session, source] = await Promise.all([checkedSession(current, true), checkedSession(saved)]);
  requireCondition(session.unitId === source.unitId && current.info.jedec === saved.info.jedec,
    "This backup belongs to a different FM-1.");
  for (const [start, end] of [[0, BOOT_AREA], [factoryStart, FLASH_SIZE]]) {
    requireCondition(equal(session.flash.subarray(start, end), source.flash.subarray(start, end)),
      "Protected flash differs. Use the exact-unit recovery procedure.");
  }
  const plan = planRestore(session, source.flash, source.unitId);
  requireCondition(equal(plan.target, source.flash), "The return image would differ from the backup.");
  return compile(plan, [[BOOT_AREA, factoryStart]], current);
}

export async function verifyResult(snapshot, plan) {
  await checkedSession(snapshot);
  requireCondition(snapshot.info.unitId === plan.unitId && equal(snapshot.bytes, plan.target),
    "The final full-flash read differs from the planned image.");
}
