// Level summary from the compact object list "uid,id,x,y[,rotation,scale_x,scale_y];...".
const SECTION = 300; // 10 blocks
const NORMAL_SPEED = 311.58; // units per second

export function analyze(compact) {
  const objects = String(compact ?? "").split(";").filter(Boolean).map((s) => s.split(",").map(Number));
  if (!objects.length) return { object_count: 0 };
  let max = 0;
  const sections = new Map(), ids = new Map(), seen = new Map(), duplicates = [];
  for (const [uid, id, x, y, ...rest] of objects) {
    max = Math.max(max, x);
    const s = Math.max(0, Math.floor(x / SECTION));
    sections.set(s, (sections.get(s) ?? 0) + 1);
    ids.set(id, (ids.get(id) ?? 0) + 1);
    const key = [id, x, y, ...rest].join(",");
    if (seen.has(key)) duplicates.push(uid);
    else seen.set(key, uid);
  }
  const count = Math.floor(max / SECTION) + 1;
  const empty = [];
  for (let s = 0; s < count && empty.length < 50; s++) if (!sections.has(s)) empty.push(s * SECTION);
  return {
    object_count: objects.length,
    length_blocks: Math.ceil(max / 30),
    duration_seconds_at_normal_speed: Math.round(max / NORMAL_SPEED),
    objects_per_section: [...sections].sort((a, b) => a[0] - b[0]).map(([s, n]) => `${s * SECTION}:${n}`).join(" "),
    empty_section_starts: empty,
    top_ids: [...ids].sort((a, b) => b[1] - a[1]).slice(0, 10).map(([id, n]) => ({ id, count: n })),
    duplicate_count: duplicates.length,
    duplicate_uids: duplicates.slice(0, 200),
  };
}
