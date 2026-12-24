'use strict';
/* VLP — распаковка кадров DXV и HAP до сжатых текстур (DXT1 / DXT5 / BC4) для видеокарты.
   Так работает Resolume Alley: процессор снимает только «внешнее» сжатие кадра, а саму текстуру
   видеокарта читает напрямую — без перевода в пиксели и обратно. Алгоритмы повторяют открытые
   декодеры ffmpeg (libavcodec/dxv.c, hapdec.c, LGPL) и формат HAP (Vidvox, открытая спецификация). */
(function (root) {
  const al = (v, m) => Math.ceil(v / m) * m;
  const rd32 = (b, o) => (b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)) >>> 0;

  // ── DXV: «CHECKPOINT» из dxv.c — 2-битные коды операций, по 16 штук в слове
  function dxvDxt1(src, p, tex) {
    const T = new Uint32Array(tex.buffer, tex.byteOffset, tex.length >> 2), n = T.length;
    let pos = 2, state = 0, value = 0, op = 0, idx = 0;
    const need = (k) => { if (p + k > src.length) throw new Error('DXV: кадр обрезан'); };
    const le32 = () => { need(4); const v = rd32(src, p); p += 4; return v; };
    const cp = (x) => {
      if (state === 0) { value = le32(); state = 16; }
      op = value & 3; value >>>= 2; state--;
      if (op === 1) idx = x;
      else if (op === 2) { need(1); idx = (src[p++] + 2) * x; if (idx > pos) throw new Error('DXV: ссылка назад'); }
      else if (op === 3) { need(2); idx = ((src[p] | (src[p + 1] << 8)) + 0x102) * x; p += 2; if (idx > pos) throw new Error('DXV: ссылка назад'); }
    };
    T[0] = le32(); T[1] = le32();
    while (pos + 2 <= n) {
      cp(2);
      if (op) { T[pos] = T[pos - idx]; pos++; T[pos] = T[pos - idx]; pos++; }
      else {
        cp(2); T[pos] = op ? T[pos - idx] : le32(); pos++;
        cp(2); T[pos] = op ? T[pos - idx] : le32(); pos++;
      }
    }
  }
  function dxvDxt5(src, p, tex) {
    const T = new Uint32Array(tex.buffer, tex.byteOffset, tex.length >> 2), n = T.length;
    let pos = 4, state = 0, value = 0, op = 0, idx = 0, run = 0;
    const need = (k) => { if (p + k > src.length) throw new Error('DXV: кадр обрезан'); };
    const le32 = () => { need(4); const v = rd32(src, p); p += 4; return v; };
    const le16 = () => { need(2); const v = src[p] | (src[p + 1] << 8); p += 2; return v; };
    const byte = () => { need(1); return src[p++]; };
    const cp = (x) => {
      if (state === 0) { value = le32(); state = 16; }
      op = value & 3; value >>>= 2; state--;
      if (op === 1) idx = x;
      else if (op === 2) { idx = (byte() + 2) * x; if (idx > pos) throw new Error('DXV: ссылка назад'); }
      else if (op === 3) { idx = (le16() + 0x102) * x; if (idx > pos) throw new Error('DXV: ссылка назад'); }
    };
    T[0] = le32(); T[1] = le32(); T[2] = le32(); T[3] = le32();
    while (pos + 2 <= n) {
      if (run) { run--; T[pos] = T[pos - 4]; pos++; T[pos] = T[pos - 4]; pos++; }
      else {
        need(1);
        if (state === 0) { value = le32(); state = 16; }
        op = value & 3; value >>>= 2; state--;
        if (op === 0) {
          let check = byte() + 1;
          if (check === 256) { let pr; do { pr = le16(); check += pr; } while (pr === 0xffff); }
          while (check && pos + 4 <= n) { T[pos] = T[pos - 4]; pos++; T[pos] = T[pos - 4]; pos++; T[pos] = T[pos - 4]; pos++; T[pos] = T[pos - 4]; pos++; check--; }
          continue;
        } else if (op === 1) {
          run = byte();
          if (run === 255) { let pr; do { pr = le16(); run += pr; } while (pr === 0xffff); }
          T[pos] = T[pos - 4]; pos++; T[pos] = T[pos - 4]; pos++;
        } else if (op === 2) {
          idx = 8 + 4 * le16();
          if (idx > pos || pos - idx + 2 > n) throw new Error('DXV: ссылка назад');
          T[pos] = T[pos - idx]; pos++; T[pos] = T[pos - idx]; pos++;
        } else { T[pos] = le32(); pos++; T[pos] = le32(); pos++; }
      }
      cp(4);
      if (pos + 2 > n) throw new Error('DXV: лишние данные');
      if (op) { if (idx > pos || pos - idx + 2 > n) throw new Error('DXV: ссылка назад'); T[pos] = T[pos - idx]; pos++; T[pos] = T[pos - idx]; pos++; }
      else {
        cp(4); if (op && (idx > pos || pos - idx + 2 > n)) throw new Error('DXV: ссылка назад');
        T[pos] = op ? T[pos - idx] : le32(); pos++;
        cp(4); T[pos] = op ? T[pos - idx] : le32(); pos++;
      }
    }
  }
  // LZF (старые DXV)
  function lzf(src, p, out) {
    let o = 0;
    while (p < src.length && o < out.length) {
      const c = src[p++];
      if (c < 32) { const l = c + 1; if (o + l > out.length || p + l > src.length) throw new Error('LZF: кадр обрезан'); out.set(src.subarray(p, p + l), o); p += l; o += l; }
      else {
        let l = c >> 5; if (l === 7) { if (p >= src.length) throw new Error('LZF: кадр обрезан'); l += src[p++]; }
        if (p >= src.length) throw new Error('LZF: кадр обрезан');
        let r = o - ((c & 0x1f) << 8) - src[p++] - 1; l += 2;
        if (r < 0) throw new Error('LZF: ссылка назад');
        while (l-- && o < out.length) out[o++] = out[r++];
      }
    }
  }


  // ── DXV High Quality (YCG6 / YG10): яркость Y — BC4 (YG10: BC5 = Y + альфа), цветность Co/Cg — BC5 в половинном размере.
  // Внешнее сжатие — таблица кодов (энтропийное кодирование) + ссылки назад по хешам; порт dxv.c (ffmpeg).
  const HMUL = 0x9E3779B1; const ST = [0, 0, 0]; // статистика видов таблиц кодов (для проверки)
  const hsh16 = (t, o) => Math.imul(HMUL, t[o] | (t[o + 1] << 8)) >>> 24;
  const hsh24 = (t, o) => Math.imul(HMUL, t[o] | (t[o + 1] << 8) | (t[o + 2] << 16)) >>> 24;
  const BAD = (m) => { throw new Error('DXV HQ: ' + m); };
  class Rd { constructor(b, p) { this.b = b; this.p = p; }
    left() { return this.b.length - this.p; }
    u8() { if (this.p >= this.b.length) BAD('кадр обрезан'); return this.b[this.p++]; }
    u16() { if (this.p + 2 > this.b.length) BAD('кадр обрезан'); const v = this.b[this.p] | (this.b[this.p + 1] << 8); this.p += 2; return v; }
    u32() { if (this.p + 4 > this.b.length) BAD('кадр обрезан'); const v = rd32(this.b, this.p); this.p += 4; return v; } }
  function fillLtable(g, table) {
    let half = 512, bits = 1023, left = 1024, mask = g.u32() >>> 2, counter = 0, rshift = 10, lshift = 30;
    while (left) {
      if (counter >= 256) BAD('таблица');
      const value = bits & mask; left = (left - value) >>> 0;
      mask >>>= rshift; lshift -= rshift; table[counter++] = value;
      if (lshift < 16) { if (g.left() <= 0) BAD('таблица'); mask = (mask + ((g.u16() << lshift) >>> 0)) >>> 0; lshift += 16; }
      if (left < half) { half >>= 1; bits >>= 1; rshift--; }
    }
    while (counter > 0 && !table[counter - 1]) counter--;
    if (counter <= 0) BAD('таблица');
    for (let i = counter; i < 256; i++) table[i] = 0;
    if (lshift >= 16) g.p -= 2;
    return counter;
  }
  function fillOptable(t0, n, v1, v2, nx) {
    const t2 = new Uint32Array(256);
    t2[0] = t0[0];
    for (let i = 0; i < n - 1; i++) t2[i + 1] = t0[i + 1] + t2[i];
    let k = 0, x = 0, j = 2;
    if (!t2[0]) { do k++; while (!t2[k]); }
    for (let i = 1024; i > 0; i--) { v1[x] = k; for (; k < 256 && j > t2[k]; k++); x = (x - 383) & 0x3ff; j++; }
    for (let i = 0; i < n; i++) t2[i] = t0[i];
    for (let i = 0; i < 1024; i++) {
      const a = v1[i], b = t2[a]; t2[a]++;
      const z = 31 - Math.clz32(b); if (z > 10) BAD('таблица кодов');
      v2[i] = 10 - z; nx[i] = (b << v2[i]) - 1024;
    }
  }
  function getOpcodes(g, table, n, dst, size) {
    const v1 = new Uint8Array(1024), v2 = new Uint8Array(1024), nx = new Int32Array(1024);
    fillOptable(table, n, v1, v2, nx);
    const base = g.p, b = g.b, bits = g.u32();
    const end = Math.floor((bits + 7) / 8) - 4;
    if (end <= 0 || g.left() < end) BAD('коды');
    let off = end, next = rd32(b, base + end);
    const rshift = ((((bits & 0xff) - 1) & 7) + 15); let lshift = 32 - rshift, idx = (next >>> rshift) & 0x3ff;
    for (let i = 0; i < size; i++) {
      dst[i] = v1[idx]; const val = v2[idx], sum = val + lshift;
      const x = ((next << lshift) >>> 1) >>> (31 - val);
      off -= sum >> 3; lshift = sum & 7; idx = x + nx[idx];
      if (off < 0 || off > end) BAD('коды');
      next = rd32(b, base + off);
    }
    g.p += end;
  }
  function opcodes(g, dst, size) {
    const pos = g.p, flag = g.b[g.p]; ST[flag & 3 ? (flag & 3) === 1 ? 1 : 2 : 0]++;
    if ((flag & 3) === 0) { g.p++; if (g.left() < size) BAD('коды'); dst.set(g.b.subarray(g.p, g.p + size)); g.p += size; }
    else if ((flag & 3) === 1) { g.p++; dst.fill(g.u8(), 0, size); }
    else { const t = new Uint32Array(256), n = fillLtable(g, t); getOpcodes(g, t, n, dst, size); }
    return g.p - pos;
  }
  // один 8-байтный кусок: s = { d, oi, st } — позиция записи, номер кода, счётчик повтора.
  // Горячий цикл (до миллиона вызовов на 4K-кадр) — без замыканий, чтение через переменные модуля.
  let B = null, BP = 0, BN = 0, W = null;
  const u8 = () => { if (BP >= BN) BAD('кадр обрезан'); return B[BP++]; };
  const u16 = () => { if (BP + 2 > BN) BAD('кадр обрезан'); const v = B[BP] | (B[BP + 1] << 8); BP += 2; return v; };
  const u32 = () => { if (BP + 4 > BN) BAD('кадр обрезан'); const v = rd32(B, BP); BP += 4; return v; };
  const w16 = (o, v) => { W[o] = v; W[o + 1] = v >> 8; };
  const r16 = (o) => W[o] | (W[o + 1] << 8);
  const cp4 = (o, f) => { W[o] = W[f]; W[o + 1] = W[f + 1]; W[o + 2] = W[f + 2]; W[o + 3] = W[f + 3]; };
  const put4 = (o, v) => { W[o] = v; W[o + 1] = v >> 8; W[o + 2] = v >> 16; W[o + 3] = v >>> 24; };
  const ref = (t) => { const r = t[u8()]; if (r < 0) BAD('ссылка'); return r; };
  const far = (d, back) => { const v = back * (u16() + 1); if (v > d) BAD('ссылка назад'); return d - v; };
  function cgo(g, T, ops, opn, s, tab0, tab1, offset) {
    B = g.b; BP = g.p; BN = g.b.length; W = T;
    const d = s.d, back = 8 + offset;
    if (s.st <= 0) {
      if (s.oi >= opn) BAD('коды кончились');
      const op = ops[s.oi++];
      if (op === 0) {
        let v = u8();
        if (v === 255) { let c; do { if (BP >= BN) BAD('кадр обрезан'); c = u16(); v += c; } while (c === 0xffff); }
        cp4(d, d - back); cp4(d + 4, d - (4 + offset));
        s.st = v + 3; // «goto done»: тот же повтор + уменьшение счётчика
      } else {
        let a, c, e, h0 = false, h1 = false;
        switch (op) {
          case 1: cp4(d, d - back); cp4(d + 4, d - (4 + offset)); break;
          case 2: a = far(d, back); cp4(d, a); cp4(d + 4, a + 4); h0 = h1 = true; break;
          case 3: put4(d, u32()); put4(d + 4, u32()); h0 = h1 = true; break;
          case 4: c = ref(tab1); w16(d, u16()); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, u16()); T[d + 7] = u8(); h0 = true; break;
          case 5: c = ref(tab1); w16(d, u16()); w16(d + 2, u16()); T[d + 4] = u8(); w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h0 = h1 = true; break;
          case 6: a = ref(tab1); c = ref(tab1); w16(d, u16()); w16(d + 2, r16(a)); T[d + 4] = T[a + 2]; w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h0 = true; break;
          case 7: a = far(d, back); w16(d, u16()); w16(d + 2, r16(a + 2)); cp4(d + 4, a + 4); h0 = h1 = true; break;
          case 8: a = ref(tab0); w16(d, r16(a)); w16(d + 2, u16()); put4(d + 4, u32()); h1 = true; break;
          case 9: a = ref(tab0); c = ref(tab1); w16(d, r16(a)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, u16()); T[d + 7] = u8(); h1 = true; break;
          case 10: a = ref(tab0); c = ref(tab1); w16(d, r16(a)); w16(d + 2, u16()); T[d + 4] = u8(); w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h1 = true; break;
          case 11: a = ref(tab0); c = ref(tab1); e = ref(tab1); w16(d, r16(a)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, r16(e)); T[d + 7] = T[e + 2]; break;
          case 12: a = ref(tab0); c = far(d, back); w16(d, r16(a)); w16(d + 2, r16(c + 2)); cp4(d + 4, c + 4); h1 = true; break;
          case 13: w16(d, r16(d - back)); w16(d + 2, u16()); put4(d + 4, u32()); h1 = true; break;
          case 14: c = ref(tab1); w16(d, r16(d - back)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, u16()); T[d + 7] = u8(); h1 = true; break;
          case 15: c = ref(tab1); w16(d, r16(d - back)); w16(d + 2, u16()); T[d + 4] = u8(); w16(d + 5, r16(c)); T[d + 7] = T[c + 2]; h1 = true; break;
          case 16: c = ref(tab1); e = ref(tab1); w16(d, r16(d - back)); w16(d + 2, r16(c)); T[d + 4] = T[c + 2]; w16(d + 5, r16(e)); T[d + 7] = T[e + 2]; break;
          case 17: a = back * (u16() + 1); if (a > d) BAD('ссылка назад'); w16(d, r16(d - back)); w16(d + 2, r16(d - a + 2)); cp4(d + 4, d - a + 4); h1 = true; break;
          default: break;
        }
        if (h0) tab0[hsh16(T, d)] = d;
        if (h1) tab1[hsh24(T, d + 2)] = d + 2;
      }
    } else { cp4(d, d - back); cp4(d + 4, d - (4 + offset)); s.st--; }
    if (d + 8 > T.length) BAD('лишние данные');
    s.d = d + 8; g.p = BP;
  }
  const newTab = () => new Int32Array(256).fill(-1);
  function hqYo(g, T, ops) {
    const opOff = g.u32(), opSize = g.u32(), start = g.p;
    if (opOff < 8 || opOff - 8 > g.left() || opSize > ops.length) BAD('заголовок');
    g.p += opOff - 8; const skip = opcodes(g, ops, opSize); g.p = start;
    const t0 = newTab(), t1 = newTab();
    const v = g.u32(), vv = g.u32();
    T[0] = v; T[1] = v >> 8; T[2] = v >> 16; T[3] = v >>> 24; T[4] = vv; T[5] = vv >> 8; T[6] = vv >> 16; T[7] = vv >>> 24;
    t0[hsh16(T, 0)] = 0; t1[hsh24(T, 2)] = 2;
    const s = { d: 8, oi: 0, st: 0 };
    while (s.d < T.length) cgo(g, T, ops, opSize, s, t0, t1, 0);
    g.p = start + opOff + skip - 8;
  }
  function hqCocg(g, T, ops0, ops1) {
    const opOff = g.u32(), n0 = g.u32(), n1 = g.u32(), start = g.p;
    if (opOff < 12 || opOff - 12 > g.left() || n0 > ops0.length || n1 > ops1.length) BAD('заголовок');
    g.p += opOff - 12; const k0 = opcodes(g, ops0, n0), k1 = opcodes(g, ops1, n1); g.p = start;
    for (let i = 0; i < 16; i++) T[i] = g.u8();
    const a0 = newTab(), a1 = newTab(), b0 = newTab(), b1 = newTab();
    a0[hsh16(T, 0)] = 0; a1[hsh24(T, 2)] = 2; b0[hsh16(T, 8)] = 8; b1[hsh24(T, 10)] = 10;
    const s0 = { d: 16, oi: 0, st: 0 }, s1 = { d: 0, oi: 0, st: 0 };
    while (s0.d + 10 < T.length) {
      cgo(g, T, ops0, n0, s0, a0, a1, 8); s1.d = s0.d;
      cgo(g, T, ops1, n1, s1, b0, b1, 8); s0.d = s1.d;
    }
    g.p = start - 12 + opOff + k0 + k1;
  }
  let hqOps = null;
  /** DXV HQ → { fmt:'ycg6'|'yg10', data (Y / Y+альфа), chroma (Co+Cg), tw, th, cw, ch } */
  function dxvHQ(pkt, w, h, tag) {
    // цветность: размер как считает ffmpeg (слева направо, целыми) — при высоте, где половина не кратна 4, это «полряда» блоков лишних
    const tw = al(w, 16), th = al(h, 4), cw = tw / 2, cBlocks = Math.floor(Math.floor((cw / 4) * th / 2) / 4), ch = Math.ceil(cBlocks / (cw / 4)) * 4;
    const y10 = tag === 'YG10', g = new Rd(pkt, 12);
    const T = new Uint8Array(y10 ? tw * th : tw * th / 2), C0 = new Uint8Array(cBlocks * 16), C = cBlocks * 16 === cw / 4 * (ch / 4) * 16 ? C0 : new Uint8Array(cw / 4 * (ch / 4) * 16);
    if (pkt[6]) { T.set(pkt.subarray(12, 12 + T.length)); return { fmt: y10 ? 'yg10' : 'ycg6', data: T, chroma: C, tw, th, cw, ch }; }
    const n = tw * th;
    if (!hqOps || hqOps.n !== n) hqOps = { n, o: [new Uint8Array(n / 16), new Uint8Array(n / 32), new Uint8Array(n / 32), new Uint8Array(n / 16)] };
    const O = hqOps.o;
    if (y10) hqCocg(g, T, O[0], O[3]); else hqYo(g, T, O[0]);
    hqCocg(g, C0, O[1], O[2]);
    if (C !== C0) C.set(C0); // неполный ряд блоков дополняем нулями — текстура целыми рядами
    return { fmt: y10 ? 'yg10' : 'ycg6', data: T, chroma: C, tw, th, cw, ch, premult: false }; // цвет «как есть», как у Resolume
  }

  /** Кадр DXV → { fmt:'dxt1'|'dxt5'|'ycg6'|'yg10', data, tw, th, premult } */
  function dxv(pkt, w, h) {
    const tw = al(w, 16), th = al(h, 4);
    let tag = rd32(pkt, 0), p = 4, fmt = '', raw = false, lz = false;
    const s = String.fromCharCode(pkt[3], pkt[2], pkt[1], pkt[0]);
    if (s === 'DXT1') fmt = 'dxt1'; else if (s === 'DXT5') fmt = 'dxt5';
    else if (s === 'YCG6' || s === 'YG10') return dxvHQ(pkt, w, h, s);
    else {
      const old = tag >>> 24; const vmaj = (old & 0x0f) - 1;
      if (old & 0x80) raw = true; else lz = true;
      if (old & 0x40) fmt = 'dxt5'; else if (old & 0x20 || vmaj === 1) fmt = 'dxt1'; else throw new Error('DXV: неизвестный вариант');
    }
    if (!lz && !raw) { raw = !!pkt[6]; p = 12; }
    const tex = new Uint8Array(tw * th / (fmt === 'dxt1' ? 2 : 1));
    if (raw) tex.set(pkt.subarray(p, p + tex.length));
    else if (lz) lzf(pkt, p, tex);
    else if (fmt === 'dxt1') dxvDxt1(pkt, p, tex); else dxvDxt5(pkt, p, tex);
    return { fmt, data: tex, tw, th, premult: false }; // DXV с альфой: цвет «как есть» — шейдер домножит сам
  }

  // ── HAP: секции «размер + тип», второе сжатие — snappy, «сложные» кадры — по кускам
  function snappy(src, p, end, out, o) {
    const E = (m) => { throw new Error('snappy: ' + m); }, olen = out.length;
    let len = 0, shift = 0, b;
    do { if (p >= end || shift > 28) E('длина'); b = src[p++]; len += (b & 0x7f) * 2 ** shift; shift += 7; } while (b & 0x80);
    if (o + len > olen) E('за границей');
    const stop = o + len;
    while (p < end && o < stop) {
      const tag = src[p++], t = tag & 3;
      if (t === 0) {
        let l = tag >> 2;
        if (l >= 60) { const k = l - 59; l = 0; for (let i = 0; i < k; i++) { if (p >= end) E('обрезан'); l += src[p++] * 2 ** (8 * i); } }
        l += 1; if (o + l > olen || p + l > end) E('за границей');
        out.set(src.subarray(p, p + l), o); p += l; o += l;
      } else {
        let l, off;
        if (t === 1) { if (p >= end) E('обрезан'); l = ((tag >> 2) & 7) + 4; off = ((tag >> 5) << 8) | src[p++]; }
        else if (t === 2) { if (p + 2 > end) E('обрезан'); l = (tag >> 2) + 1; off = src[p] | (src[p + 1] << 8); p += 2; }
        else { if (p + 4 > end) E('обрезан'); l = (tag >> 2) + 1; off = rd32(src, p); p += 4; }
        if (off > o) E('ссылка назад');
        if (o + l > olen) E('за границей');
        let r = o - off;
        while (l--) out[o++] = out[r++];
      }
    }
    return o;
  }
  function section(b, p) {
    if (p + 4 > b.length) throw new Error('HAP: секция обрезана');
    let size = b[p] | (b[p + 1] << 8) | (b[p + 2] << 16), type = b[p + 3], hdr = 4;
    if (size === 0) { if (p + 8 > b.length) throw new Error('HAP: секция обрезана'); size = rd32(b, p + 4); hdr = 8; }
    if (p + hdr + size > b.length) throw new Error('HAP: секция обрезана');
    return { type, start: p + hdr, end: p + hdr + size };
  }
  const HAP_FMT = { 0x0b: 'dxt1', 0x0e: 'dxt5', 0x0f: 'ycocg', 0x01: 'bc4' };
  function hapTexture(b, sec, tw, th) {
    const fmt = HAP_FMT[sec.type & 0x0f], comp = sec.type >> 4;
    if (!fmt) throw new Error('HAP: этот вид текстуры не поддерживается');
    const size = tw * th / (fmt === 'dxt1' || fmt === 'bc4' ? 2 : 1), out = new Uint8Array(size);
    if (comp === 0x0a) out.set(b.subarray(sec.start, Math.min(sec.end, sec.start + size)));
    else if (comp === 0x0b) snappy(b, sec.start, sec.end, out, 0);
    else if (comp === 0x0c) {
      // инструкции: 0x02 — сжатие каждого куска, 0x03 — размеры кусков, 0x04 — смещения (необязательно)
      const di = section(b, sec.start);
      let comps = null, sizes = null, offs = null;
      for (let p = di.start; p < di.end;) {
        const s = section(b, p);
        if (s.type === 0x02) comps = b.subarray(s.start, s.end);
        else if (s.type === 0x03) { sizes = []; for (let q = s.start; q + 4 <= s.end; q += 4) sizes.push(rd32(b, q)); }
        else if (s.type === 0x04) { offs = []; for (let q = s.start; q + 4 <= s.end; q += 4) offs.push(rd32(b, q)); }
        p = s.end;
      }
      if (!comps || !sizes) throw new Error('HAP: нет таблицы кусков');
      let src = di.end, o = 0;
      for (let i = 0; i < sizes.length; i++) {
        const a = offs && i < offs.length ? di.end + offs[i] : src, e = a + sizes[i];
        if (e > b.length) throw new Error('HAP: кусок за границей');
        if (i < comps.length && comps[i] === 0x0b) o = snappy(b, a, e, out, o);
        else { if (o + sizes[i] > out.length) throw new Error('HAP: кусок за границей'); out.set(b.subarray(a, e), o); o += sizes[i]; }
        src = e;
      }
    } else throw new Error('HAP: неизвестное сжатие');
    return { fmt, data: out };
  }
  /** Кадр HAP → { fmt, data, tw, th, alpha? } (alpha — BC4 у Hap Q Alpha) */
  function hap(pkt, w, h) {
    const tw = al(w, 4), th = al(h, 4), top = section(pkt, 0);
    if ((top.type & 0x0f) === 0x0d) {
      // несколько текстур: Hap Q + альфа
      const a = section(pkt, top.start), b2 = section(pkt, a.end);
      const c = hapTexture(pkt, a, tw, th), al2 = hapTexture(pkt, b2, tw, th);
      return { fmt: c.fmt === 'ycocg' ? 'ycocg+a' : c.fmt, data: c.data, alpha: al2.data, tw, th };
    }
    const t = hapTexture(pkt, top, tw, th);
    return { fmt: t.fmt, data: t.data, tw, th };
  }
  /** fourcc → распаковщик кадра */
  function decoderFor(fourcc) {
    if (fourcc === 'DXD3' || fourcc === 'DXDI') return dxv;
    if (/^Hap[15YMA]$/.test(fourcc)) return hap;
    return null;
  }
  root.TexDec = { _st: ST, _hq: { opcodes, fillLtable, Rd }, dxv, hap, decoderFor, snappy, lzf };
})(typeof window !== 'undefined' ? window : globalThis);
