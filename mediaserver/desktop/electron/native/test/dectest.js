// то же на JS (texdec.js + movIndex) — эталон
const fs = require('fs'), path = require('path');
const V = path.join(__dirname, '..', '..', 'vlp');
global.window = undefined; require(path.join(V, 'texdec.js')); const TD = globalThis.TexDec;
const { movIndex } = require(path.join(V, 'engine', 'dxvpost.js'));
const fnv = (arrs) => { let h = 1469598103934665603n; const P = 1099511628211n, M = (1n << 64n) - 1n; for (const a of arrs) if (a) for (const c of a) { h ^= BigInt(c); h = (h * P) & M; } return h.toString(16).padStart(16, '0'); };
const out = [];
const line = (i, t) => out.push(t ? `${i} ${t.fmt} ${t.tw} ${t.th} ${fnv([t.data, t.chroma, t.alpha])}` : `${i} ERR`);
const dec = (fc, pk, w, h) => { const d = TD.decoderFor(fc); try { return d(pk, w, h); } catch (e) { return null; } };
const [mode, file, a3, a4, a5] = process.argv.slice(2);
if (mode === 'file') {
  const ix = movIndex(file); out.push(`INDEX ${ix.fourcc} ${ix.w} ${ix.h} ${ix.count}`);
  const fd = fs.openSync(file, 'r'), mx = a3 ? +a3 : ix.count;
  for (let i = 0; i < ix.count && i < mx; i++) { const pk = Buffer.alloc(ix.sizes[i]); fs.readSync(fd, pk, 0, pk.length, ix.offs[i]); line(i, dec(ix.fourcc, new Uint8Array(pk.buffer, pk.byteOffset, pk.length), ix.w, ix.h)); }
} else {
  const b = fs.readFileSync(file); let p = 0, i = 0;
  while (p + 4 <= b.length) { const n = b.readUInt32LE(p); p += 4; const pk = new Uint8Array(b.buffer, b.byteOffset + p, n).slice(); p += n; line(i++, dec(a3, pk, +a4, +a5)); }
}
process.stdout.write(out.join('\n') + '\n');
