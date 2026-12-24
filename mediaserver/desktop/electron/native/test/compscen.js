// Наборы для сверки композиции: кадры всех видов и сцены из нескольких слоёв с поворотом, масштабом, прозрачностью и всеми режимами.
'use strict';
const fs = require('fs'), path = require('path');
const R = require('./compref.js');
const DATA = path.join(__dirname, 'data');
function frames(D, movIndex) {
  const F = {}, pk = (f, i) => { const file = path.join(DATA, f), ix = movIndex(file), fd = fs.openSync(file, 'r'), b = Buffer.alloc(ix.sizes[i]); fs.readSync(fd, b, 0, b.length, ix.offs[i]); fs.closeSync(fd); return [ix, new Uint8Array(b)]; };
  const bin = (f, k) => { const b = fs.readFileSync(path.join(DATA, f)); let p = 0; for (let i = 0; ; i++) { const n = b.readUInt32LE(p); p += 4; if (i === k) return new Uint8Array(b.subarray(p, p + n)); p += n; } };
  for (const [name, f] of [['dxt1', 'th1.mov'], ['dxt5', 'thA.mov'], ['ycocg', 'thq.mov']]) { const [ix, p] = pk(f, 5); F[name] = { t: D.decodePacket(ix.fourcc, p, ix.w, ix.h), vw: ix.w, vh: ix.h }; }
  F.ycg6 = { t: D.decodePacket('DXD3', bin('hq6.bin', 2), 256, 144), vw: 256, vh: 144 };
  F.yg10 = { t: D.decodePacket('DXD3', bin('hq10.bin', 3), 256, 144), vw: 256, vh: 144 };
  // HAP Q α: кадр HAP Q + своя альфа (градиент кругами) в BC4
  { const q = F.ycocg.t, a = new Uint8Array(q.tw * q.th / 2); for (let by = 0; by < q.th / 4; by++) for (let bx = 0; bx < q.tw / 4; bx++) { const o = (by * q.tw / 4 + bx) * 8; a[o] = (bx * 9) & 255; a[o + 1] = (by * 13 + 40) & 255; for (let j = 2; j < 8; j++) a[o + j] = (bx * 31 + by * 17 + j * 53) & 255; }
    F['ycocg+a'] = { t: Object.assign({}, q, { fmt: 'ycocg+a', alpha: a }), vw: q.tw, vh: q.th }; }
  return F;
}
// сцены: база (HAP Q во весь кадр), сверху повёрнутый слой с прозрачностью и режимом, третий слой «Добавить», затемнение
function scenes() {
  const W = 400, H = 240, out = [];
  for (const bm of Object.keys(R.BMS)) out.push({ name: 'режим ' + bm, W, H, dark: 0.25, layers: [
    { f: 'ycocg', inv: R.layerInv(W, H, 0, 0, 0, W / 320, H / 180), q: [-160, -90, 320, 180], a: 1, bm: 'source-over' },
    { f: 'dxt5', inv: R.layerInv(W, H, 30, -12, 12, 0.8, 0.8), q: [-160, -90, 320, 180], a: 0.7, bm },
    { f: 'yg10', inv: R.layerInv(W, H, -60, 40, -25, 0.6, 0.5), q: [-128, -72, 256, 144], a: 0.5, bm: 'lighter' }] });
  out.push({ name: 'DXV HQ и HAP Q α', W, H, dark: 0, layers: [
    { f: 'dxt1', inv: R.layerInv(W, H, 0, 0, 0, 1.25, 1.25), q: [-160, -90, 320, 180], a: 1, bm: 'source-over' },
    { f: 'ycg6', inv: R.layerInv(W, H, 10, 10, 33, 1.1, 0.9), q: [-128, -72, 256, 144], a: 0.9, bm: 'screen' },
    { f: 'ycocg+a', inv: R.layerInv(W, H, -20, 5, -8, 0.7, 0.7), q: [-160, -90, 320, 180], a: 1, bm: 'source-over' }] });
  return out;
}
module.exports = { frames, scenes };
