import { FINISH } from "./upstream/protocol.js";
import { FLASH_SIZE, parsePackage, sha256Hex } from "./upstream/formats.js";
import { capture, planInstall, planReturn } from "./install-plan.mjs";
import { execute, identifyRuntime, probe } from "./session.mjs";

const stock = ["FM-1_015", "FM-1_016"];
const custom = ["FM-1_92210003", "FM-1_92200105", "FM-1_92200200", "FM-1_92200201", "FM-1_92200202", "FM-1_92200203", "FM-1_92361036", "FM-1_92361037", "FM-1_92361039", "FM-1_92361040", "FM-1_92361041"];
const bob = "FM-1_92361041";
const helpers = {
  "stage-fm1.fwsc": "8661314ea47576ce005a4a7a4f57d088ee59c30041da32f4b9c2e542b68c7456",
  "stage-fm1-listed.fwsc": "2b1c877a944baddbfdd8a2c63567be69867ef7eb2fd9c7acad44a827a46f7abd",
};
const isStage = ({ info }) => info?.kind === "stage";

export function helperFor(identity) {
  if (![...stock, ...custom].includes(identity)) {
    throw new Error("This FM-1 firmware has no tested browser update path.");
  }
  return stock.includes(identity) ? "stage-fm1.fwsc" : "stage-fm1-listed.fwsc";
}

async function startBrowserHelper(access, identity, readAsset, onStage) {
  const name = helperFor(identity);
  const bytes = await readAsset(name);
  if (await sha256Hex(bytes) !== helpers[name]) throw new Error("The update helper failed verification.");
  const runtime = await probe(access, ({ identity: reply }) =>
    reply === identity || (custom.includes(identity) && reply === identity.slice(0, 8)));
  if (!runtime) throw new Error("The selected FM-1 stopped responding. Check the USB cable.");
  try {
    onStage();
    await runtime.unit.serveUpdate(parsePackage(bytes).image, { finish: FINISH.APP, idleMs: 15000 });
  } finally {
    runtime.close();
  }
  const deadline = Date.now() + 45000;
  while (Date.now() < deadline) {
    const device = await probe(access, isStage);
    if (device) return device;
    await new Promise((resolve) => setTimeout(resolve, 500));
  }
  throw new Error("The browser helper did not start. The firmware transfer did not begin.");
}

export async function directInstall({ access, readAsset, persist, onStage, onBackup, onWrite, traceRestart }) {
  const originalIdentity = await identifyRuntime(access);
  const assets = await Promise.all(["BB-BOB-r41-stage-candidate.fwsc", "timbres.bank", "voice.bank", "art.bank"].map(readAsset));
  const helper = await startBrowserHelper(access, originalIdentity, readAsset, onStage);
  let transferring = false;
  try {
    const saved = await capture(helper.unit, onBackup);
    const plan = await planInstall(saved, assets[0], assets.slice(1), { allowStartupCleanup: true });
    await persist({ ...saved, originalIdentity });
    transferring = true;
    await execute(access, helper, { ...plan, after: bob }, saved, onWrite, traceRestart);
  } finally {
    // On a failed transfer, keep the helper available for recovery.
    try { if (!transferring) helper.unit.restart(); }
    finally { helper.close(); }
  }
}

export async function directRestore({ access, saved, readAsset, onStage, onBackup, onWrite, traceRestart }) {
  if (saved.bytes.length !== FLASH_SIZE || await sha256Hex(saved.bytes) !== saved.sha256) {
    throw new Error("The saved backup failed verification.");
  }
  const helper = await probe(access, isStage) ??
    await startBrowserHelper(access, await identifyRuntime(access), readAsset, onStage);
  try {
    const current = await capture(helper.unit, onBackup);
    const plan = await planReturn(current, saved);
    await execute(access, helper, { ...plan, after: saved.originalIdentity }, current, onWrite, traceRestart);
  } finally {
    helper.close();
  }
}
