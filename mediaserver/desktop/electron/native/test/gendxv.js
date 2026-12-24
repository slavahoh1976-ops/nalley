// генератор правильных сжатых кадров DXV (DXT1/DXT5): повторяет логику декодера и случайно выбирает все виды кодов
const fs = require('fs');
let seed = +(process.argv[2] || 99); const r = () => (seed = (seed * 1103515245 + 12345) >>> 0) / 4294967296;
const ri = (n) => Math.floor(r() * n);
function enc(dxt5, W, H) {
  const N = W * H / (dxt5 ? 4 : 8), out = []; let slot = -1, cnt = 0, sh = 0;
  const u8 = (v) => out.push(v & 255), u16 = (v) => { u8(v); u8(v >> 8); }, u32 = (v) => { u16(v); u16(v >>> 16); };
  const op = (o) => { if (cnt === 0) { slot = out.length; u32(0); cnt = 16; sh = 0; } out[slot + (sh >> 3)] |= (o & 3) << (sh & 7); sh += 2; cnt--; };
  const tex = new Uint32Array(N); let pos = 0;
  const lit = () => { const v = r() < .3 ? tex[ri(pos)] : (r() * 4294967296) >>> 0; tex[pos++] = v; u32(v); };
  // одна «cp(x)»: 0 — литерал, 1 — x назад, 2 — (байт+2)*x, 3 — (u16+0x102)*x
  const cp = (x, word) => {
    const ch = [0]; if (pos >= x) ch.push(1); if (pos >= 2 * x) ch.push(2); if (pos >= 0x102 * x) ch.push(3);
    const o = ch[ri(ch.length)]; op(o); let idx = 0;
    if (o === 1) idx = x; else if (o === 2) { const k = ri(Math.min(256, Math.floor(pos / x) - 1)); u8(k); idx = (k + 2) * x; }
    else if (o === 3) { const k = ri(Math.min(65536, Math.floor(pos / x) - 0x101)); u16(k); idx = (k + 0x102) * x; }
    return [o, idx];
  };
  const copy = (idx, n) => { for (let i = 0; i < n; i++) { tex[pos] = tex[pos - idx]; pos++; } };
  const half = (x) => { // вторая половина блока
    const [o, idx] = cp(x); if (o) { copy(idx, 2); return; }
    const [a, ia] = cp(x); if (a) copy(ia, 1); else lit();
    const [b, ib] = cp(x); if (b) copy(ib, 1); else lit();
  };
  if (!dxt5) { lit(); lit(); while (pos + 2 <= N) half(2); }
  else {
    lit(); lit(); lit(); lit(); let run = 0;
    while (pos + 2 <= N) {
      if (run) { run--; copy(4, 2); }
      else {
        const m = r(); let o = m < .1 ? 0 : m < .25 ? 1 : m < .45 ? 2 : 3;
        if (o === 0) { const room = (N - pos) / 4; let c = 1 + ri(Math.min(room, r() < .1 ? 600 : 8)); op(0);
          if (c >= 256) { u8(255); let rest = c - 256; while (rest >= 0xffff) { u16(0xffff); rest -= 0xffff; } u16(rest); } else u8(c - 1);
          copy(4, 4 * c); continue; }
        if (o === 1) { const room = (N - pos) / 4 - 1; let c = ri(Math.max(1, Math.min(room, r() < .1 ? 400 : 6))); op(1);
          if (c >= 255) { u8(255); let rest = c - 255; while (rest >= 0xffff) { u16(0xffff); rest -= 0xffff; } u16(rest); } else u8(c); run = c; copy(4, 2); }
        else if (o === 2) { if (pos < 8) { op(3); lit(); lit(); } else { const k = ri(Math.min(65536, Math.floor((pos - 8) / 4) + 1)); op(2); u16(k); copy(8 + 4 * k, 2); } }
        else { op(3); lit(); lit(); }
      }
      half(4);
    }
  }
  u32(0); // запас: декодер DXT5 требует хотя бы байт впереди
  const hdr = [0, 1, 0, 0, 0, 0, 0, 0]; const t = dxt5 ? 'DXT5' : 'DXT1';
  const pk = Buffer.from([t.charCodeAt(3), t.charCodeAt(2), t.charCodeAt(1), t.charCodeAt(0), 0, 3, 0, 0, 0, 0, 0, 0, ...out]);
  return { pk, tex: Buffer.from(tex.buffer) };
}
const save = (name, pk) => { const parts = []; for (const p of pk) { const h = Buffer.alloc(4); h.writeUInt32LE(p.length); parts.push(h, Buffer.from(p)); } fs.writeFileSync(name, Buffer.concat(parts)); };
global.window = undefined; require('../../vlp/texdec.js'); const TD = globalThis.TexDec;
for (const d5 of [false, true]) {
  const pk = [[], [], [], []]; let good = 0;
  for (let i = 0; i < 400; i++) { const W = [64, 256, 640, 1024][i % 4], H = [64, 128, 360, 512][i % 4]; const e = enc(d5, W, H); pk[i % 4].push(e.pk);
    try { const t = TD.dxv(new Uint8Array(e.pk), W, H); if (Buffer.from(t.data).equals(e.tex)) good++; } catch (x) {} }
  pk.forEach((a, k) => save(`/tmp/g_${d5 ? 'dxt5' : 'dxt1'}_${k}.bin`, a));
  pk.forEach((a, k) => save(`/tmp/gm_${d5 ? 'dxt5' : 'dxt1'}_${k}.bin`, a.flatMap((b) => [0, 1, 2, 3, 4].map(() => { const c = Buffer.from(b); const n = 1 + ri(4); for (let j = 0; j < n; j++) { const at = 12 + ri(c.length - 12); if (r() < .5) c[at] = ri(256); else c[at] ^= 1 << ri(8); } return r() < .15 ? c.subarray(0, ri(c.length)) : c; })))); console.log(d5 ? 'DXT5' : 'DXT1', 'JS раскодировал точно как задумано:', good, '/ 400');
}
