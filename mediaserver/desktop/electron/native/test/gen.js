// пакеты для сверки: настоящие DXV HQ (кодировщик VLP) и случайные кадры всех видов (фаззинг)
const fs = require('fs'), path = require('path');
const { encodeFrame } = require(path.join(__dirname, '..', '..', '..', '..', '..', 'src', 'engine', 'dxvhq.js'));
let seed = 12345; const rnd = () => (seed = (seed * 1103515245 + 12345) >>> 0) / 4294967296;
const save = (name, pkts) => { const parts = []; for (const p of pkts) { const h = Buffer.alloc(4); h.writeUInt32LE(p.length); parts.push(h, Buffer.from(p)); } fs.writeFileSync(name, Buffer.concat(parts)); };
// HQ: картинки — градиенты, шум, полосы, плоские участки (повторы → коды ссылок)
const W = 256, H = 144, hq = [[], []];
for (let k = 0; k < 24; k++) {
  const rgba = new Uint8Array(W * H * 4);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const i = (y * W + x) * 4, kind = k % 4;
    const v = kind === 0 ? [x, y * 1.7, (x + y) / 2] : kind === 1 ? [rnd() * 255, rnd() * 255, rnd() * 255] : kind === 2 ? [((x >> 4) & 1) * 255, ((y >> 3) & 1) * 200, 80] : [x < 128 ? 30 : 220, 90, y < 72 ? 10 : 250];
    rgba[i] = v[0]; rgba[i + 1] = v[1]; rgba[i + 2] = v[2]; rgba[i + 3] = (x * 3 + y) & 255;
  }
  hq[0].push(encodeFrame(rgba, W, H, false)); hq[1].push(encodeFrame(rgba, W, H, true));
}
save('/tmp/hq6.bin', hq[0]); save('/tmp/hq10.bin', hq[1]);
// фаззинг: правильные заголовки + случайное тело (ветки кодов проходятся случайными битами)
const fz = (tag, n, len) => { const out = []; for (let i = 0; i < n; i++) { const L = 16 + Math.floor(rnd() * len); const b = new Uint8Array(L); for (let j = 0; j < L; j++) b[j] = rnd() * 256; tag(b); out.push(b); } return out; };
const tag4 = (s) => (b) => { b[0] = s.charCodeAt(3); b[1] = s.charCodeAt(2); b[2] = s.charCodeAt(1); b[3] = s.charCodeAt(0); b[4] = 0; b[5] = 3; b[6] = 0; b[7] = 0; };
save('/tmp/fz_dxt1.bin', fz(tag4('DXT1'), 3000, 4000));
save('/tmp/fz_dxt5.bin', fz(tag4('DXT5'), 3000, 4000));
save('/tmp/fz_ycg6.bin', fz((b) => { tag4('YCG6')(b); b[12] = 8 + (b[12] & 63); b[13] = b[14] = b[15] = 0; }, 3000, 3000));
save('/tmp/fz_lzf.bin', fz((b) => { b[3] = 0x01 | 0x40; }, 2000, 3000));
// HAP: секция snappy (0xBE = snappy+dxt5) и куски (0xCE), случайное содержимое
save('/tmp/fz_hap.bin', fz((b) => { const n = b.length - 4; b[0] = n & 255; b[1] = (n >> 8) & 255; b[2] = (n >> 16) & 255; b[3] = rnd() < .5 ? 0xBE : 0xCE; }, 3000, 3000));
console.log('ok');
