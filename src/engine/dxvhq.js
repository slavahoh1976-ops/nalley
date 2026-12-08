// NAlley — запись DXV 3 High Quality (YCG6) и High Quality With Alpha (YG10).
// Формат кадра повторяет то, что читает декодер DXV (libavcodec/dxv.c, LGPL):
//   заголовок 12 байт: метка («6GCY» / «01GY»), версия 3.0, флаг «без сжатия» = 0, размер;
//   яркость Y — текстура BC4 (YG10: BC5 = Y + альфа), цветность Co/Cg — BC5 в половинном размере.
// Текстуры упакованы «кодами операций»: серии повторов, ссылки на уже встречавшиеся блоки и блоки как есть.
// Таблица кодов хранится без сжатия (флаг 0). Это законная, но не самая плотная форма записи.
'use strict';

const al = (v, m) => Math.ceil(v / m) * m;

// BC4: 16 значений блока 4×4 → 8 байт (опорные значения и индексы по 3 бита)
function bc4(v, out, o) {
  let mn = 255, mx = 0;
  for (let i = 0; i < 16; i++) { const a = v[i]; if (a < mn) mn = a; if (a > mx) mx = a; }
  out[o] = mx; out[o + 1] = mn;
  if (mx === mn) { out[o + 2] = out[o + 3] = out[o + 4] = out[o + 5] = out[o + 6] = out[o + 7] = 0; return; }
  const span = mx - mn;
  let lo = 0, hi = 0; // 8 индексов по 3 бита = 24 бита в каждой половине
  for (let i = 0; i < 16; i++) {
    const s = Math.round(((mx - v[i]) * 7) / span); // 0 = mx … 7 = mn
    const code = s === 0 ? 0 : s === 7 ? 1 : s + 1;
    if (i < 8) lo |= code << (3 * i); else hi |= code << (3 * (i - 8));
  }
  out[o + 2] = lo & 255; out[o + 3] = (lo >> 8) & 255; out[o + 4] = (lo >> 16) & 255;
  out[o + 5] = hi & 255; out[o + 6] = (hi >> 8) & 255; out[o + 7] = (hi >> 16) & 255;
}

/**
 * Один кадр RGBA (w×h, прямая альфа) → пакет DXV HQ.
 * alpha: YG10 (цвет домножается на альфу — так DXV хранит прозрачность).
 */
function encodeFrame(rgba, w, h, alpha) {
  const CW = al(w, 16), CH = al(h, 4);
  // плоскости Y (и A) в размере текстуры, края повторяются
  const Y = new Uint8Array(CW * CH), A = alpha ? new Uint8Array(CW * CH) : null;
  const cw = CW / 2, ch = CH / 2;
  const CO = new Uint8Array(cw * ch), CG = new Uint8Array(cw * ch);
  const px = (x, y) => (Math.min(y, h - 1) * w + Math.min(x, w - 1)) * 4;
  for (let y = 0; y < CH; y++) {
    for (let x = 0; x < CW; x++) {
      const p = px(x, y);
      let r = rgba[p], g = rgba[p + 1], b = rgba[p + 2];
      if (alpha) { const a = rgba[p + 3]; A[y * CW + x] = a; if (a < 255) { r = (r * a + 127) / 255; g = (g * a + 127) / 255; b = (b * a + 127) / 255; } }
      Y[y * CW + x] = Math.min(255, Math.max(0, Math.round((r + 2 * g + b) / 4)));
    }
  }
  for (let y = 0; y < ch; y++) {
    for (let x = 0; x < cw; x++) {
      let co = 0, cg = 0;
      for (let k = 0; k < 4; k++) {
        const p = px(x * 2 + (k & 1), y * 2 + (k >> 1));
        let r = rgba[p], g = rgba[p + 1], b = rgba[p + 2];
        if (alpha) { const a = rgba[p + 3]; if (a < 255) { r = r * a / 255; g = g * a / 255; b = b * a / 255; } }
        co += (r - b) / 2; cg += (-r + 2 * g - b) / 4;
      }
      CO[y * cw + x] = Math.min(255, Math.max(0, Math.round(co / 4 + 128)));
      CG[y * cw + x] = Math.min(255, Math.max(0, Math.round(cg / 4 + 128)));
    }
  }
  // текстуры: блоки построчно, как их читает декодер
  const v = new Uint8Array(16);
  const texBlocks = (plane, W, bw, bh, out, stride, at) => {
    for (let by = 0; by < bh; by++) {
      for (let bx = 0; bx < bw; bx++) {
        for (let yy = 0; yy < 4; yy++) for (let xx = 0; xx < 4; xx++) v[yy * 4 + xx] = plane[(by * 4 + yy) * W + bx * 4 + xx];
        bc4(v, out, (by * bw + bx) * stride + at);
      }
    }
  };
  const bw = CW / 4, bh = CH / 4;
  const tex = Buffer.alloc(bw * bh * (alpha ? 16 : 8));
  texBlocks(Y, CW, bw, bh, tex, alpha ? 16 : 8, 0);
  if (alpha) texBlocks(A, CW, bw, bh, tex, 16, 8);
  const cbw = cw / 4, cbh = Math.floor(ch / 4);
  const ctex = Buffer.alloc(cbw * cbh * 16);
  texBlocks(CO, cw, cbw, cbh, ctex, 16, 0);
  texBlocks(CG, cw, cbw, cbh, ctex, 16, 8);

  const parts = [];
  if (alpha) parts.push(packTwo(tex)); else parts.push(packOne(tex));
  parts.push(packTwo(ctex));
  const body = Buffer.concat(parts);
  const hd = Buffer.alloc(12);
  hd.write(alpha ? '01GY' : '6GCY', 0, 'latin1');
  hd[4] = 4; hd[5] = 0; hd[6] = 0; hd[7] = 0;
  hd.writeUInt32LE(body.length, 8);
  return Buffer.concat([hd, body]);
}

// Упаковка потока 8-байтных блоков кодами операций декодера DXV:
//   0 — повтор предыдущего блока серией (от 4 блоков), 1 — повтор предыдущего,
//   2 — копия блока, встречавшегося раньше (до 65536 блоков назад), 3 — блок как есть.
// Возвращает коды (по одному на блок, кроме блоков внутри серии) и данные к каждому блоку.
function packStream(tex, stride, at, n) {
  const ops = [], data = new Array(n), last = new Map();
  const key = (i) => tex.toString('latin1', i * stride + at, i * stride + at + 8);
  const same = (i, j) => tex.compare(tex, i * stride + at, i * stride + at + 8, j * stride + at, j * stride + at + 8) === 0;
  last.set(key(0), 0);
  for (let i = 1; i < n;) {
    if (same(i, i - 1)) {
      let r = 1;
      while (i + r < n && same(i + r, i + r - 1)) r++;
      if (r >= 4) {
        let v = r - 4;
        if (v < 255) data[i] = Buffer.from([v]);
        else {
          const parts = [255]; v -= 255;
          while (v >= 0xffff) { parts.push(0xff, 0xff); v -= 0xffff; }
          parts.push(v & 255, v >> 8);
          data[i] = Buffer.from(parts);
        }
        ops.push(0);
      } else for (let k = 0; k < r; k++) ops.push(1);
      i += r;
      continue;
    }
    const k = key(i), j = last.get(k);
    if (j !== undefined && i - j - 1 <= 0xffff) {
      const b = Buffer.alloc(2); b.writeUInt16LE(i - j - 1, 0); data[i] = b; ops.push(2);
    } else { data[i] = tex.subarray(i * stride + at, i * stride + at + 8); ops.push(3); }
    last.set(k, i);
    i++;
  }
  return { ops: Buffer.from(ops), data };
}
// одна текстура из 8-байтных блоков (Y у YCG6): первый блок как есть
function packOne(tex) {
  const n = tex.length / 8, st = packStream(tex, 8, 0, n);
  const d = Buffer.concat([tex.subarray(0, 8), ...st.data.filter(Boolean)]);
  const hd = Buffer.alloc(8); hd.writeUInt32LE(8 + d.length, 0); hd.writeUInt32LE(st.ops.length, 4);
  return Buffer.concat([hd, d, opsBlock(st.ops)]);
}
// две чередующиеся половины по 8 байт (BC5: Y+альфа или Co+Cg): первые 16 байт как есть,
// дальше декодер берёт данные по очереди: половина 0, половина 1 для каждого блока
function packTwo(tex) {
  const n = tex.length / 16, s0 = packStream(tex, 16, 0, n), s1 = packStream(tex, 16, 8, n);
  const parts = [tex.subarray(0, 16)];
  for (let i = 1; i < n; i++) { if (s0.data[i]) parts.push(s0.data[i]); if (s1.data[i]) parts.push(s1.data[i]); }
  const d = Buffer.concat(parts);
  const hd = Buffer.alloc(12); hd.writeUInt32LE(12 + d.length, 0); hd.writeUInt32LE(s0.ops.length, 4); hd.writeUInt32LE(s1.ops.length, 8);
  return Buffer.concat([hd, d, opsBlock(s0.ops), opsBlock(s1.ops)]);
}
// таблица кодов: если все одинаковые — 2 байта (флаг 1 + значение), иначе как есть (флаг 0)
function opsBlock(ops) {
  if (!ops.length) return Buffer.from([1, 3]); // пустая таблица
  let same = true;
  for (let i = 1; i < ops.length; i++) if (ops[i] !== ops[0]) { same = false; break; }
  return same ? Buffer.from([1, ops[0]]) : Buffer.concat([Buffer.from([0]), ops]);
}

module.exports = { encodeFrame, bc4 };
