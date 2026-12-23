// Decides which mods declare callable capabilities (mod.json "data"."gd-ai-bridge", protocol 1).
export function evaluateMods(mods) {
  return (Array.isArray(mods) ? mods : []).map(({ bridge, ...m }) => {
    let integration = "none", capabilities = [];
    if (bridge !== undefined && bridge !== null) {
      if (typeof bridge !== "object" || !Number.isInteger(bridge.protocol)) integration = "invalid";
      else if (bridge.protocol !== 1) integration = "incompatible";
      else if (!m.enabled || !m.loaded) integration = "unavailable";
      else {
        capabilities = (Array.isArray(bridge.capabilities) ? bridge.capabilities : [])
          .filter((c) => c && typeof c.id === "string" && /^[a-z0-9_.-]{1,64}$/.test(c.id))
          .map((c) => ({ id: c.id, description: String(c.description ?? ""), input_schema: c.input_schema ?? null }));
        if (capabilities.length) integration = "available";
      }
    }
    return { ...m, integration, capabilities };
  });
}

export function findCapability(mods, modId, capId) {
  const mod = mods.find((m) => m.id === modId);
  if (!mod) return { error: `Mod "${modId}" is not installed.` };
  if (mod.integration !== "available") return { error: `Mod "${modId}" declares no callable capability (${mod.integration}).` };
  const cap = mod.capabilities.find((c) => c.id === capId);
  return cap ? { mod, cap } : { error: `Mod "${modId}" does not declare "${capId}".` };
}
