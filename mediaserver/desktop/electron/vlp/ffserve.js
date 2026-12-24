// VLP — сервер кадров для плеера: ffmpeg читает файл прямо с диска и отдаёт
// несжатые кадры (YUV) и звук (float32) интерфейсу. Так играются любые кодеки и контейнеры,
// которые знает ffmpeg (HAP, DXV, ProRes, HEVC, MPEG-2, DNxHD, AVI, MXF…), без промежуточных копий.
// Слушает только 127.0.0.1 и требует случайный ключ.
'use strict';
const http = require('http');
const crypto = require('crypto');
const { spawn } = require('child_process');
const fs = require('fs');

function atempo(speed) {
  const out = [];
  let s = speed;
  while (s > 2) { out.push('atempo=2'); s /= 2; }
  while (s < 0.5) { out.push('atempo=0.5'); s /= 0.5; }
  if (Math.abs(s - 1) > 1e-4) out.push(`atempo=${s.toFixed(4)}`);
  return out;
}
const num = (v, d) => { const n = Number(v); return Number.isFinite(n) ? n : d; };
const even = (n) => Math.max(2, Math.round(n / 2) * 2);

/** Аргументы ffmpeg для кадров. q: { p, ss, dur, w, h, fps, alpha, rev, step, n } */
// ── аппаратное декодирование (как в VLC): Mac — VideoToolbox, Windows — D3D11VA. Кадры декодирует видеокарта,
// процессор только переводит их в нужный размер. Если видеокарта не справилась — молча повтор на процессоре.
// Mac на Intel (и Mojave): у большинства нет аппаратного H.265 / ProRes — VideoToolbox там медленнее процессора, не используем.
// На Apple Silicon видеокарта распаковывает всё.
const oldMac = process.platform === 'darwin' && (process.arch !== 'arm64' || parseInt(require('os').release(), 10) < 20);
const HW = process.platform === 'darwin' ? (oldMac ? null : { api: 'videotoolbox', codecs: /^(h264|hevc|prores|vp9|av1)$/ })
  : process.platform === 'win32' ? { api: 'd3d11va', codecs: /^(h264|hevc|vp9|av1)$/ }
  : process.env.VLP_FORCE_HW ? { api: process.env.VLP_FORCE_HW, codecs: /^(h264|hevc|prores|vp9|av1)$/ } : null; // для проверки на других системах
const hwFailed = new Set(); // кодеки, на которых видеокарта отказала, — больше не пробуем
const hwFor = (vcodec) => (HW && process.env.VLP_NO_HW !== '1' && vcodec && HW.codecs.test(vcodec) && !hwFailed.has(vcodec) ? HW.api : '');
function videoArgs(q) {
  const ss = Math.max(0, num(q.ss, 0)), dur = num(q.dur, 0), fps = Math.max(1, num(q.fps, 25));
  const w = even(num(q.w, 640)), h = even(num(q.h, 360)), step = Math.max(1, Math.round(num(q.step, 1)));
  const n = Math.max(0, Math.round(num(q.n, 0)));
  // DXV High Quality (YCoCg): снимаем пометку, плоскости Y/Co/Cg уходят в плеер как есть — цвет считает видеокарта
  const vf = q.ycgco === '1' ? ['setparams=colorspace=unknown:range=pc', `fps=${fps}`] : [`fps=${fps}`];
  if (step > 1) vf.push(`framestep=${step}`);
  vf.push(q.ycgco === '1' ? `scale=${w}:${h}:flags=bilinear:in_range=pc:out_range=pc` : `scale=${w}:${h}:flags=bilinear`);
  if (q.rev === '1') vf.push('reverse');
  vf.push(`format=${q.alpha === '1' ? 'yuva420p' : 'yuv420p'}`);
  const a = ['-hide_banner', '-v', 'error', '-nostdin'];
  if (ss > 0) a.push('-ss', ss.toFixed(4));
  const hw = q.nohw === '1' || q.alpha === '1' ? '' : hwFor(q.vc); // с альфой — только процессор: видеокарта её теряет
  if (hw) a.push('-hwaccel', hw);
  a.push('-i', q.p);
  if (dur > 0) a.push('-t', dur.toFixed(4));
  a.push('-an', '-sn', '-dn', '-vf', vf.join(','));
  if (n) a.push('-frames:v', String(n));
  a.push('-f', 'rawvideo', 'pipe:1');
  return { args: a, w, h, frameBytes: w * h * (q.alpha === '1' ? 2.5 : 1.5), hw };
}
/** Аргументы ffmpeg для звука: стерео 48 кГц float32. q: { p, ss, speed } */
function audioArgs(q) {
  const ss = Math.max(0, num(q.ss, 0)), speed = num(q.speed, 1);
  const af = ['aresample=48000', ...atempo(speed)];
  const a = ['-hide_banner', '-v', 'error', '-nostdin'];
  if (ss > 0) a.push('-ss', ss.toFixed(4));
  a.push('-i', q.p, '-vn', '-sn', '-dn', '-map', '0:a:0?', '-af', af.join(','), '-ac', '2', '-ar', '48000', '-f', 'f32le', 'pipe:1');
  return a;
}

const idxCache = new Map(); // путь → { mtime, ix }
function getIndex(p) {
  const mt = fs.statSync(p).mtimeMs, c = idxCache.get(p);
  if (c && c.mtime === mt) return c.ix;
  let ix = null;
  try { ix = require('./engine/dxvpost.js').movIndex(p); } catch { ix = null; }
  idxCache.set(p, { mtime: mt, ix });
  if (idxCache.size > 64) idxCache.delete(idxCache.keys().next().value);
  return ix;
}
function servePackets(kind, q, res) {
  const ix = getIndex(q.p);
  if (kind === '/ix') {
    res.setHeader('Content-Type', 'application/json');
    return res.end(JSON.stringify(ix && ix.gpu ? { ok: true, fourcc: ix.fourcc, w: ix.w, h: ix.h, fps: ix.fps, count: ix.count } : { ok: false, fourcc: ix && ix.fourcc }));
  }
  if (!ix || !ix.gpu) { res.statusCode = 415; return res.end('не DXV/HAP'); }
  const i0 = Math.max(0, Math.min(ix.count - 1, Math.floor(num(q.i, 0)))), n = Math.max(1, Math.min(64, Math.floor(num(q.n, 1)))), step = Math.max(1, Math.floor(num(q.step, 1)));
  const list = [];
  for (let k = 0, i = i0; k < n && i < ix.count; k++, i += step) list.push(i);
  // ответ: для каждого кадра — номер (u32), размер (u32), данные
  let total = 0; for (const i of list) total += 8 + ix.sizes[i];
  const out = Buffer.allocUnsafe(total);
  const fd = fs.openSync(q.p, 'r');
  try {
    let o = 0;
    for (const i of list) {
      out.writeUInt32LE(i, o); out.writeUInt32LE(ix.sizes[i], o + 4); o += 8;
      fs.readSync(fd, out, o, ix.sizes[i], ix.offs[i]); o += ix.sizes[i];
    }
  } finally { fs.closeSync(fd); }
  res.setHeader('Content-Type', 'application/octet-stream');
  res.end(out);
}
function createFrameServer(getFfmpeg) {
  const token = crypto.randomBytes(16).toString('hex');
  const procs = new Set();
  const server = http.createServer((req, res) => {
    const u = new URL(req.url, 'http://127.0.0.1');
    const q = Object.fromEntries(u.searchParams);
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Expose-Headers', 'X-W, X-H, X-Frame-Bytes, X-HW');
    res.setHeader('Cache-Control', 'no-store');
    if (q.tok !== token) { res.statusCode = 403; return res.end('нет доступа'); }
    if (!q.p || !fs.existsSync(q.p)) { res.statusCode = 404; return res.end('файл не найден'); }
    // DXV / HAP: кадры прямо из файла (сжатые текстуры) — распаковку и показ делает видеокарта, как в Alley
    if (u.pathname === '/ix' || u.pathname === '/pk') return servePackets(u.pathname, q, res);
    let args;
    if (u.pathname === '/v') {
      const v = videoArgs(q);
      args = v.args;
      res.setHeader('X-W', v.w); res.setHeader('X-H', v.h); res.setHeader('X-Frame-Bytes', v.frameBytes); res.setHeader('X-HW', v.hw || 'cpu');
      if (v.hw) return runHw(q, v, res, req);
    } else if (u.pathname === '/a') args = audioArgs(q);
    else { res.statusCode = 404; return res.end(); }
    res.setHeader('Content-Type', 'application/octet-stream');
    const proc = spawn(getFfmpeg(), args, { windowsHide: true });
    procs.add(proc);
    let err = '';
    proc.stderr.on('data', (d) => { err = (err + d).slice(-2000); });
    let sent = 0;
    proc.stdout.on('data', (d) => { sent += d.length; });
    proc.stdout.pipe(res, { end: false }); // поток с обратным давлением: ffmpeg ждёт, пока плеер не заберёт кадры
    const kill = () => { try { proc.kill('SIGKILL'); } catch { /* уже завершён */ } };
    req.on('close', kill);
    res.on('close', kill);
    proc.on('close', (code) => {
      procs.delete(proc);
      if (res.writableEnded) return;
      // ffmpeg ничего не выдал — отдаём плееру настоящую причину
      if (!sent && !res.headersSent && u.pathname === '/v') {
        res.statusCode = 500; res.setHeader('Content-Type', 'text/plain; charset=utf-8');
        const why = err.split(/\r?\n/).map((x) => x.trim()).filter(Boolean).slice(-3).join(' · ');
        return res.end('ffmpeg не выдал ни одного кадра' + (why ? ': ' + why : code ? ` (код ${code})` : ''));
      }
      res.end();
    });
    proc.on('error', (e) => { procs.delete(proc); if (!res.headersSent) res.statusCode = 500; res.end(String(e.message)); });
  });
  // декодирование видеокартой; если ffmpeg не выдал ни одного кадра — тот же запрос заново на процессоре
  function runHw(q, v, res, req) {
    res.setHeader('Content-Type', 'application/octet-stream');
    let cur = null, closed = false, sent = 0;
    const kill = () => { closed = true; try { cur && cur.kill('SIGKILL'); } catch { /* */ } };
    req.on('close', kill); res.on('close', kill);
    const start = (args, hw) => {
      const proc = spawn(getFfmpeg(), args, { windowsHide: true }); cur = proc; procs.add(proc);
      let err = '';
      proc.stderr.on('data', (d) => { err = (err + d).slice(-2000); });
      proc.stdout.on('data', (d) => { sent += d.length; });
      proc.stdout.pipe(res, { end: false });
      proc.on('close', (code) => {
        procs.delete(proc);
        if (closed || res.writableEnded) return;
        if (!sent && hw) { hwFailed.add(q.vc); if (!res.headersSent) res.setHeader('X-HW', 'cpu'); return start(videoArgs(Object.assign({}, q, { nohw: '1' })).args, ''); }
        if (!sent) {
          res.statusCode = 500;
          const why = err.split(/\r?\n/).map((x) => x.trim()).filter(Boolean).slice(-3).join(' · ');
          return res.end('ffmpeg не выдал ни одного кадра' + (why ? ': ' + why : code ? ` (код ${code})` : ''));
        }
        res.end();
      });
      proc.on('error', () => { procs.delete(proc); if (hw && !sent) { hwFailed.add(q.vc); start(videoArgs(Object.assign({}, q, { nohw: '1' })).args, ''); } else if (!res.writableEnded) res.end(); });
    };
    start(v.args, v.hw);
  }
  return new Promise((resolve) => {
    server.listen(0, '127.0.0.1', () => resolve({
      port: server.address().port, token,
      close() { for (const p of procs) { try { p.kill('SIGKILL'); } catch { /* */ } } server.close(); },
    }));
  });
}

module.exports = { createFrameServer, videoArgs, audioArgs, hwFor, HW };
