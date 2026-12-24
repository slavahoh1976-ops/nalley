'use strict';
/* Движок медиасервера — фоновый поток распаковки DXV/HAP.
   Если у потока есть доступ к диску (программа для Windows), он сам читает кадры из файла:
   без главного процесса и без HTTP, параллельно с интерфейсом — как у Hippotizer/d3.
   Иначе (браузер) — как раньше, через сервер кадров. Готовые текстуры уходят в окно без копирования.
   Короткий клип целиком помещается в память (кэш): со второго круга диск не нужен — он свободен для других слоёв.
   В каждом ответе — сколько прочитано с диска и сколько заняли чтение и распаковка: по этому видно, кто не успевает. */
importScripts('texdec.js');
let cfg = null; // { server, path, w, h, fourcc, cacheMB }
let FS = null, IX = null, FD = null;
let CACHE = null, CBYTES = 0, CMAX = 0; // кадр → сжатый пакет; только если весь клип помещается в бюджет
// Распаковщик на C++ (native/msdec.node): чтение наперёд, общий для всех потоков кэш клипов, распаковка в 4–12 раз быстрее.
// Нет модуля или клип не открылся — работает распаковка на JS ниже, как раньше.
let ND = null, NH = null;
try {
  if (typeof require === 'function') {
    const fs = require('fs'), path = require('path'), url = require('url');
    const here = path.dirname(url.fileURLToPath(self.location.href));
    const { movIndex } = require(path.join(here, 'engine', 'dxvpost.js'));
    FS = { fs, movIndex };
    if (!(typeof process !== 'undefined' && process.env && process.env.MS_NODEC)) {
      try { ND = require(path.join(here, '..', 'native', 'build', 'Release', 'msdec.node').replace('app.asar' + path.sep, 'app.asar.unpacked' + path.sep)); } catch (e) { ND = null; }
    }
  }
} catch (e) { FS = null; }
const now = () => performance.now();
function openDirect(p) {
  if (!FS) return false;
  try { if (FD != null) FS.fs.closeSync(FD); } catch (e) { /* */ }
  FD = null; IX = null;
  try { const ix = FS.movIndex(p); if (!ix || !ix.gpu) return false; IX = ix; FD = FS.fs.openSync(p, 'r'); return true; } catch (e) { IX = null; FD = null; return false; }
}
// пакет кадра i: из памяти (копия — исходник остаётся в кэше) или с диска
function packet(i, st) {
  const c = CACHE && CACHE.get(i);
  if (c) { st.hit++; return c.slice(); }
  const sz = IX.sizes[i], pk = new Uint8Array(sz); // свой буфер на кадр: он уходит в окно вместе с текстурой
  const t = now(); FS.fs.readSync(FD, pk, 0, sz, IX.offs[i]); st.rms += now() - t; st.rb += sz;
  if (CACHE && CBYTES + sz <= CMAX) { CACHE.set(i, pk.slice()); CBYTES += sz; }
  return pk;
}
self.onmessage = async (e) => {
  const m = e.data;
  if (m.type === 'open') {
    cfg = m;
    if (NH && ND) { try { ND.close(NH.h); } catch (e) { /* */ } }
    NH = null;
    if (ND && m.native !== false && TexDec.decoderFor(m.fourcc)) {
      try { NH = ND.open(m.path, Math.max(0, (m.cacheMB || 0) * 1048576), m.workers || 1); } catch (e) { NH = null; }
    }
    if (NH) {
      cfg.direct = true;
      self.postMessage({ id: 0, info: { direct: true, native: true, bytes: NH.bytes, count: NH.count, cache: !!NH.cache } });
      return;
    }
    cfg.direct = openDirect(m.path);
    CACHE = null; CBYTES = 0; CMAX = 0;
    let total = 0;
    if (cfg.direct) {
      for (let i = 0; i < IX.count; i++) total += IX.sizes[i];
      // бюджет на поток: клип помещается целиком — кэшируем; длинный — нет (иначе кэш вытеснял бы сам себя)
      const budget = Math.max(0, (m.cacheMB || 0) * 1048576), share = budget / Math.max(1, m.workers || 1);
      if (budget && total <= budget) { CACHE = new Map(); CMAX = share * 1.5 + 64 * 1048576; }
    }
    self.postMessage({ id: 0, info: { direct: !!cfg.direct, bytes: total, count: IX ? IX.count : 0, cache: !!CACHE } });
    return;
  }
  if (m.type === 'close') { if (NH && ND) { try { ND.close(NH.h); } catch (e) { /* */ } } NH = null; return; }
  if (m.type !== 'get' || !cfg) return;
  if (NH) {
    try {
      const r = ND.get(NH.h, m.i0 | 0, m.n | 0, m.step | 0 || 1), transfer = [];
      for (const t of r.frames) { transfer.push(t.data.buffer); if (t.alpha) transfer.push(t.alpha.buffer); if (t.chroma) transfer.push(t.chroma.buffer); }
      self.postMessage({ id: m.id, frames: r.frames, direct: true, native: true, st: r.st, cached: r.cached }, transfer);
    } catch (err) { self.postMessage({ id: m.id, error: String(err && err.message || err) }); }
    return;
  }
  const dec = TexDec.decoderFor(cfg.fourcc);
  const st = { rb: 0, rms: 0, dms: 0, hit: 0 };
  try {
    const frames = [], transfer = [];
    const push = (i, pk) => {
      const t0 = now(), t = dec(pk, cfg.w, cfg.h); st.dms += now() - t0;
      if (!t) return false;
      t.i = i; frames.push(t); transfer.push(t.data.buffer); if (t.alpha) transfer.push(t.alpha.buffer); if (t.chroma) transfer.push(t.chroma.buffer);
      return true;
    };
    if (cfg.direct) {
      // step < 0 — кадры назад (реверс)
      const i0 = Math.max(0, Math.min(IX.count - 1, m.i0 | 0)), n = Math.max(1, Math.min(64, m.n | 0)), st0 = m.step | 0 || 1, step = st0 < 0 ? Math.min(-1, st0) : Math.max(1, st0);
      for (let k = 0, i = i0; k < n && i >= 0 && i < IX.count; k++, i += step) {
        if (!push(i, packet(i, st))) { self.postMessage({ id: m.id, unsupported: true }); return; }
      }
    } else {
      // сервер кадров умеет только вперёд: назад — по кадру за запрос
      const sp = (m.step | 0) || 1, reqs = sp > 0 ? [[m.i0, m.n, sp]] : Array.from({ length: Math.max(1, m.n | 0) }, (_, k) => [m.i0 + k * sp, 1, 1]).filter((x) => x[0] >= 0);
      for (const [ri, rn, rs] of reqs) {
      const u = new URLSearchParams({ tok: cfg.server.token, p: cfg.path, i: ri, n: rn, step: rs });
      const t0 = now(), r = await fetch(`http://127.0.0.1:${cfg.server.port}/pk?${u}`, { cache: 'no-store' });
      if (!r.ok) throw new Error(await r.text());
      const b = new Uint8Array(await r.arrayBuffer()); st.rms += now() - t0; st.rb += b.length;
      for (let p = 0; p + 8 <= b.length;) {
        const i = (b[p] | (b[p + 1] << 8) | (b[p + 2] << 16) | (b[p + 3] << 24)) >>> 0;
        const n = (b[p + 4] | (b[p + 5] << 8) | (b[p + 6] << 16) | (b[p + 7] << 24)) >>> 0;
        p += 8;
        if (!push(i, b.subarray(p, p + n))) { self.postMessage({ id: m.id, unsupported: true }); return; }
        p += n;
      }
      }
    }
    self.postMessage({ id: m.id, frames, direct: !!cfg.direct, st, cached: CBYTES }, transfer);
  } catch (err) { self.postMessage({ id: m.id, error: String(err && err.message || err) }); }
};
