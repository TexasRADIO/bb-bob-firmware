// Device transfer uses M-Flasher's existing MIDI protocol and pinned RAM stage.
import { crc32, sha256Hex } from "./upstream/formats.js";
import { FINISH, Link, Unit, findPorts } from "./upstream/protocol.js";
import { Updater } from "./upstream/bb1-ota.mjs";
import { capture, planInstall, planReturn } from "./install-plan.mjs";
import { matchRomReceipt } from "./rom-receipt.mjs";

const bob = "FM-1_92361040";
export async function probe(access, accept) {
  let match;
  const seen = new Set();
  try {
    for (const { input, output } of findPorts(access)) {
      if (seen.has(input.id)) throw new Error("Ambiguous FM-1 MIDI ports. Leave one unit connected.");
      seen.add(input.id);
      const link = new Link(input, output);
      const unit = new Unit(link);
      let retained = false;
      try {
        const identity = await unit.identity(300);
        if (!/^(?:ota-)?FM-1_\d+$/.test(identity ?? "")) continue;
        if (match) throw new Error("More than one FM-1 responded. Leave one unit connected.");
        const info = identity.startsWith("ota-") ? await unit.info(750) : null;
        match = { identity, info, unit, close: () => link.close() };
        retained = true;
      } finally {
        if (!retained) link.close();
      }
    }
    if (match && accept(match)) return match;
    match?.close();
    return null;
  } catch (error) {
    match?.close();
    throw error;
  }
}

export async function identifyRuntime(access) {
  const device = await new Updater(access).find(({ model }) => model === "FM-1");
  if (!device) throw new Error("Connect one FM-1 while it is running its current firmware.");
  device.link.close();
  return device.id.text;
}

async function waitRuntime(access, identity, traceRestart) {
  traceRestart?.({ event: "restart-check", expected: identity });
  const device = await new Updater(access, traceRestart).waitFor(({ text }) => text === identity, 60000);
  if (!device) {
    traceRestart?.({ event: "unconfirmed", expected: identity });
    throw new Error("The browser couldn’t verify the firmware after restart. Keep your backup.");
  }
  traceRestart?.({ event: "confirmed", identity: device.id.text });
  device.link.close();
}

// Production-facing route: the published M-Flasher RAM helper is started
// from verified ROM by the operator. This path never stages code in flash.
export async function requireRamHelper(access) {
  const device = await probe(access, ({ info }) => info?.kind === "stage");
  if (!device) throw new Error("Start the FM-1 RAM helper in M-Flasher, then try again.");
  return device;
}

export async function execute(access, device, plan, saved, onProgress, traceRestart) {
  try {
    const info = await device.unit.info();
    if (info?.unitId !== plan.unitId || info.jedec !== saved.info.jedec ||
        info.capacity !== saved.info.capacity ||
        await device.unit.check(0, saved.info.capacity) !== crc32(saved.bytes) ||
        plan.before !== saved.sha256) {
      throw new Error("The connected FM-1 changed after backup. Nothing was written.");
    }
    if (plan.image) await device.unit.serveUpdate(plan.image, { finish: FINISH.LOADER, onProgress });
    else device.unit.restart();
  } finally {
    device.close();
  }
  // The writer reads each changed sector back and acknowledges only at the end.
  await waitRuntime(access, plan.after, traceRestart);
  return { unitId: plan.unitId, sha256: await sha256Hex(plan.target), identity: plan.after };
}

export async function performInstall({ access, helper, originalIdentity, receipt, readAsset, persist, onBackup, onWrite }) {
  try {
    const saved = await capture(helper.unit, onBackup);
    matchRomReceipt(saved, receipt);
    const assets = await Promise.all(["BB-BOB-r40-art-candidate.fwsc", "timbres.bank", "voice.bank", "art.bank"].map(readAsset));
    const plan = await planInstall(saved, assets[0], assets.slice(1));
    await persist({ ...saved, originalIdentity });
    return await execute(access, helper, { ...plan, after: bob }, saved, onWrite);
  } finally {
    helper.close();
  }
}

export async function performReturn({ access, helper, saved, receipt, onBackup, onWrite }) {
  try {
    const current = await capture(helper.unit, onBackup);
    matchRomReceipt(current, receipt);
    const plan = await planReturn(current, saved);
    return await execute(access, helper, { ...plan, after: saved.originalIdentity }, current, onWrite);
  } finally {
    helper.close();
  }
}

export async function verifyAfterRestart({ access, helper, checkpoint, receipt, onBackup }) {
  try {
    const actual = await capture(helper.unit, onBackup);
    matchRomReceipt(actual, receipt);
    if (actual.info.unitId !== checkpoint.unitId || actual.sha256 !== checkpoint.sha256) {
      throw new Error("Full flash differs from the expected image. Keep your backup and check the unit before continuing.");
    }
    helper.unit.restart();
  } finally {
    helper.close();
  }
  await waitRuntime(access, checkpoint.identity);
}
