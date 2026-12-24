const fs = require('fs'); const { movIndex } = require('../../vlp/engine/dxvpost.js');
let seed = 4242; const r = () => (seed = (seed * 1103515245 + 12345) >>> 0) / 4294967296, ri = (n) => Math.floor(r() * n);
const save = (name, pk) => { const parts = []; for (const p of pk) { const h = Buffer.alloc(4); h.writeUInt32LE(p.length); parts.push(h, Buffer.from(p)); } fs.writeFileSync(name, Buffer.concat(parts)); };
const take = (f, n) => { const ix = movIndex(f), fd = fs.openSync(f, 'r'), o = []; for (let i = 0; i < Math.min(n, ix.count); i++) { const b = Buffer.alloc(ix.sizes[i]); fs.readSync(fd, b, 0, b.length, ix.offs[i]); o.push(b); } return o; };
const mut = (src, N, from) => { const o = []; for (let i = 0; i < N; i++) { const b = Buffer.from(src[i % src.length]); const k = 1 + ri(5); for (let j = 0; j < k; j++) { const at = from + ri(Math.min(b.length - from, r() < .5 ? 64 : b.length)); if (r() < .6) b[at] = ri(256); else b[at] ^= 1 << ri(8); } o.push(r() < .15 ? b.subarray(0, ri(b.length)) : b); } return o; };
save('/tmp/m_hapY.bin', mut(take('/tmp/tcin/HAP/a.mov', 10), 1500, 4));
save('/tmp/m_hap1.bin', mut(take('/tmp/tcin/HAP/a 2.mov', 10), 1500, 4));
save('/tmp/m_hapb.bin', mut(take('/tmp/tcin/HAP/b.mov', 10), 1500, 4));
// HAP Q Alpha: внешняя секция 0x0d = YCoCg (из a.mov) + BC4 (несжатый, 0xA1)
const sec = (type, body) => { const n = body.length, h = n < 0x1000000 ? Buffer.from([n & 255, (n >> 8) & 255, n >> 16, type]) : null; return Buffer.concat([h, body]); };
const secBig = (type, body) => { const h = Buffer.alloc(8); h[3] = type; h.writeUInt32LE(body.length, 4); return Buffer.concat([h, body]); };
const qa = take('/tmp/tcin/HAP/a.mov', 6).map((f) => { const a = Buffer.alloc(1920 * 1080 / 2); for (let i = 0; i < a.length; i++) a[i] = ri(256); const inner = Buffer.concat([f, sec(0xA1, a)]); return secBig(0x0d, inner); });
save('/tmp/hapM.bin', qa); save('/tmp/m_hapM.bin', mut(qa, 600, 8));
// старый DXV на LZF: правильные потоки (литералы и ссылки назад)
const lzf = (W, H, d5) => { const len = W * H / (d5 ? 1 : 2), out = [], tex = []; while (tex.length < len) { if (tex.length < 2 || r() < .4) { const l = Math.min(1 + ri(32), len - tex.length); out.push(l - 1); for (let i = 0; i < l; i++) { const v = ri(256); out.push(v); tex.push(v); } } else { let l = 3 + ri(30); const off = 1 + ri(Math.min(tex.length, 8192)); const L = l - 2; if (L >= 7) { out.push((7 << 5) | ((off - 1) >> 8), L - 7, (off - 1) & 255); } else { out.push((L << 5) | ((off - 1) >> 8), (off - 1) & 255); } for (let i = 0; i < l && tex.length < len; i++) tex.push(tex[tex.length - off]); } }
  return Buffer.from([0, 0, 0, d5 ? 0x42 : 0x22, ...out]); };
const lz = []; for (let i = 0; i < 200; i++) lz.push(lzf(128, 64, i & 1)); save('/tmp/lz.bin', lz); save('/tmp/m_lz.bin', mut(lz, 1500, 4));
console.log('ok');
