// NAlley — сервер кадров для плеера: ffmpeg читает файл прямо с диска и отдаёт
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
  a.push('-i', q.p);
  if (dur > 0) a.push('-t', dur.toFixed(4));
  a.push('-an', '-sn', '-dn', '-vf', vf.join(','));
  if (n) a.push('-frames:v', String(n));
  a.push('-f', 'rawvideo', 'pipe:1');
  return { args: a, w, h, frameBytes: w * h * (q.alpha === '1' ? 2.5 : 1.5) };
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

function createFrameServer(getFfmpeg) {
  const token = crypto.randomBytes(16).toString('hex');
  const procs = new Set();
  const server = http.createServer((req, res) => {
    const u = new URL(req.url, 'http://127.0.0.1');
    const q = Object.fromEntries(u.searchParams);
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Expose-Headers', 'X-W, X-H, X-Frame-Bytes');
    res.setHeader('Cache-Control', 'no-store');
    if (q.tok !== token) { res.statusCode = 403; return res.end('нет доступа'); }
    if (!q.p || !fs.existsSync(q.p)) { res.statusCode = 404; return res.end('файл не найден'); }
    let args;
    if (u.pathname === '/v') {
      const v = videoArgs(q);
      args = v.args;
      res.setHeader('X-W', v.w); res.setHeader('X-H', v.h); res.setHeader('X-Frame-Bytes', v.frameBytes);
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
  return new Promise((resolve) => {
    server.listen(0, '127.0.0.1', () => resolve({
      port: server.address().port, token,
      close() { for (const p of procs) { try { p.kill('SIGKILL'); } catch { /* */ } } server.close(); },
    }));
  });
}

module.exports = { createFrameServer, videoArgs, audioArgs };
