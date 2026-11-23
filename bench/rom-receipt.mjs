import { CHIP_KEY, FM1 } from "./upstream/unit.js";

export function parseRomReceipt(receipt) {
  const key = Number(receipt?.["chip key"]);
  const jedec = Number(receipt?.flash);
  const unitId = receipt?.["unit id"];
  if (receipt?.tool !== "m-flasher 0.9.3" || receipt.model !== "FM-1" ||
      typeof receipt.loader !== "string" || !receipt.loader.startsWith("M-Flasher ") ||
      key !== CHIP_KEY || ![FM1.flashId, ...FM1.otherFlash].includes(jedec) ||
      typeof unitId !== "string" || !/^(?!0{16}|f{16})[a-f0-9]{16}$/i.test(unitId) ||
      typeof receipt.sha256 !== "string" || !/^[a-f0-9]{64}$/.test(receipt.sha256)) {
    throw new Error("Choose the JSON receipt from a full FM-1 ROM backup made with M-Flasher 0.9.3.");
  }
  return { unitId: unitId.toLowerCase(), key, jedec, sha256: receipt.sha256 };
}

export function matchRomReceipt(snapshot, receipt) {
  if (!receipt || snapshot.info.unitId !== receipt.unitId ||
      snapshot.info.key !== receipt.key || snapshot.info.jedec !== receipt.jedec ||
      snapshot.sha256 !== receipt.sha256) {
    throw new Error("The two flash reads do not match the same FM-1 ROM backup receipt.");
  }
}
