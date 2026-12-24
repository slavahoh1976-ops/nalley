// Медиа-менеджер: перекодировка роликов в кодеки движка (HAP / HAP Q / HAP Alpha) — как Media Manager у Hippotizer.
// ffmpeg — лёгкая сборка VLP (входит в установщик). Очередь по одному файлу: ffmpeg и так занимает все ядра.
// Файл пишется во временный «… .part.mov» и переименовывается только когда готов — полузаписанных роликов не бывает.
"use strict";
const fs = require("fs");
const path = require("path");
const os = require("os");
const { spawn, spawnSync } = require("child_process");

let FF = null;
function ffmpegPath(app) {
  if (FF !== null) return FF;
  const exe = process.platform === "win32" ? "ffmpeg.exe" : "ffmpeg";
  const cands = [
    process.env.MS_FFMPEG,
    app && app.isPackaged ? path.join(process.resourcesPath, "ffmpeg", exe) : null,
    path.join(__dirname, "ffmpeg", exe),
    path.join(__dirname, "..", "..", "..", "vendor", "ffmpeg", process.platform === "win32" ? "win" : "mac", exe),
  ].filter(Boolean);
  for (const c of cands) if (fs.existsSync(c)) return (FF = c);
  // в системе (для разработки)
  try { const r = spawnSync(exe, ["-hide_banner", "-version"], { timeout: 5000 }); if (r.status === 0) return (FF = exe); } catch (e) { /* нет */ }
  return (FF = "");
}

// быстрый разбор: длительность, размер, есть ли альфа (по формату пикселей)
function probe(ff, src) {
  const r = spawnSync(ff, ["-hide_banner", "-nostdin", "-i", src], { encoding: "utf8", timeout: 20000, windowsHide: true });
  const t = String(r.stderr || "");
  const d = /Duration:\s*(\d+):(\d+):(\d+(?:\.\d+)?)/.exec(t);
  const v = /Stream #\S+.*?Video:\s*([^,\n]+)(?:\([^)]*\))?,\s*([a-z0-9_]+)(?:\([^)]*\))?[^\n]*?,\s*(\d{2,5})x(\d{2,5})/.exec(t);
  const fr = /,\s*([\d.]+)\s*fps/.exec(t);
  const pix = v ? v[2] : "";
  return {
    ok: !!v, duration: d ? +d[1] * 3600 + +d[2] * 60 + +d[3] : 0,
    codec: v ? v[1].trim() : "", pix, w: v ? +v[3] : 0, h: v ? +v[4] : 0, fps: fr ? +fr[1] : 0,
    alpha: /^(yuva|rgba|bgra|argb|abgr|gbrap|ya)/.test(pix) || /(rgba|bgra)$/.test(pix),
    audio: /Stream #\S+.*?Audio:/.test(t),
  };
}

const FMT = { hap: "HAP", hap_q: "HAP Q", hap_alpha: "HAP Alpha" };
function freeName(dir, base) {
  let p = path.join(dir, base + ".mov");
  for (let n = 2; fs.existsSync(p); n++) p = path.join(dir, `${base} ${n}.mov`);
  return p;
}

function createTranscoder(app, send) {
  const Q = []; let cur = null;
  const ev = (job, o) => send(Object.assign({ id: job.id, src: job.src }, o));
  function next() {
    if (cur || !Q.length) return;
    const job = (cur = Q.shift());
    const ff = ffmpegPath(app);
    if (!ff) { ev(job, { error: "ffmpeg не найден" }); cur = null; return next(); }
    let info;
    try { info = probe(ff, job.src); } catch (e) { info = { ok: false }; }
    if (!info.ok) { ev(job, { error: "файл не читается" }); cur = null; return next(); }
    // «авто»: есть альфа → HAP Alpha; больше 4K по стороне → HAP (вдвое меньше данных); иначе HAP Q (лучше цвет)
    let fmt = job.fmt;
    if (!FMT[fmt]) fmt = info.alpha ? "hap_alpha" : Math.max(info.w, info.h) > 4096 ? "hap" : "hap_q";
    const dir = job.dir || path.join(path.dirname(job.src), "HAP");
    try { fs.mkdirSync(dir, { recursive: true }); } catch (e) { ev(job, { error: "нет доступа к папке " + dir }); cur = null; return next(); }
    const out = freeName(dir, path.basename(job.src).replace(/\.[^.]+$/, ""));
    const part = out.replace(/\.mov$/i, ".part.mov");
    // размер кадра HAP — кратный 4: дополняем поля, а не растягиваем
    const vf = [];
    if (job.maxW && info.w > job.maxW) vf.push(`scale=${job.maxW}:-2:flags=lanczos`);
    vf.push("pad=ceil(iw/4)*4:ceil(ih/4)*4:0:0:color=black@0");
    if (fmt === "hap_alpha") vf.push("format=rgba");
    const chunks = Math.max(1, Math.min(16, os.cpus().length));
    const args = ["-hide_banner", "-nostdin", "-y", "-i", job.src, "-map", "0:v:0", "-map", "0:a:0?", "-vf", vf.join(","),
      "-c:v", "hap", "-format", fmt, "-chunks", String(chunks), "-compressor", "snappy",
      "-c:a", "pcm_s16le", "-progress", "pipe:1", "-nostats", part];
    const t0 = Date.now();
    const p = spawn(ff, args, { windowsHide: true });
    job.proc = p;
    ev(job, { start: true, fmt, label: FMT[fmt], out, info });
    let buf = "", err = "", last = 0;
    p.stdout.on("data", (d) => {
      buf += d; let i;
      while ((i = buf.indexOf("\n")) >= 0) {
        const line = buf.slice(0, i).trim(); buf = buf.slice(i + 1);
        const m = /^out_time_(?:us|ms)=(\d+)/.exec(line);
        if (m && info.duration > 0) {
          const sec = +m[1] / 1e6, pct = Math.max(0, Math.min(99, Math.floor(sec / info.duration * 100)));
          const now = Date.now(); if (now - last > 400) { last = now; const sp = sec / Math.max(0.1, (now - t0) / 1000); ev(job, { pct, speed: +sp.toFixed(2), eta: sp > 0 ? Math.round((info.duration - sec) / sp) : 0 }); }
        }
      }
    });
    p.stderr.on("data", (d) => { err = (err + d).slice(-4000); });
    p.on("close", (code) => {
      job.proc = null; cur = null;
      if (job.cancel) { try { fs.unlinkSync(part); } catch (e) { /* */ } ev(job, { canceled: true }); return next(); }
      if (code === 0 && fs.existsSync(part)) {
        try { fs.renameSync(part, out); ev(job, { done: true, out, fmt, label: FMT[fmt], sec: Math.round((Date.now() - t0) / 1000), size: fs.statSync(out).size }); }
        catch (e) { ev(job, { error: "не удалось сохранить: " + e.message }); }
      } else {
        try { fs.unlinkSync(part); } catch (e) { /* */ }
        const why = err.split(/\r?\n/).filter((l) => /error|invalid|failed|not/i.test(l)).slice(-2).join(" · ") || ("код " + code);
        ev(job, { error: why });
      }
      next();
    });
  }
  return {
    available: () => !!ffmpegPath(app),
    start(job) { job.id = String(job.id); Q.push(job); ev(job, { queued: true, pos: Q.length + (cur ? 1 : 0) }); next(); return true; },
    cancel(id) {
      id = String(id);
      const i = Q.findIndex((j) => j.id === id); if (i >= 0) { const [j] = Q.splice(i, 1); ev(j, { canceled: true }); return true; }
      if (cur && cur.id === id && cur.proc) { cur.cancel = true; try { cur.proc.kill(); } catch (e) { /* */ } return true; }
      return false;
    },
  };
}
// самотест: ffmpeg рисует 2 с тестовой картинки в H.264, медиа-менеджер перекодирует её в HAP Q, движок проверяет файл
function selfTest(app, timeoutMs = 120000) {
  return new Promise((res) => {
    const ff = ffmpegPath(app); if (!ff) return res({ ok: false, why: "нет ffmpeg" });
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), "ms-tc-")), src = path.join(dir, "src.mp4");
    const g = spawnSync(ff, ["-hide_banner", "-v", "error", "-y", "-f", "lavfi", "-i", "testsrc2=s=1278x718:r=25:d=2", "-c:v", "mpeg4", "-q:v", "4", src], { timeout: 60000, windowsHide: true });
    if (g.status !== 0 || !fs.existsSync(src)) return res({ ok: false, why: "ffmpeg не сделал исходник: " + String(g.stderr || "").slice(-300) });
    const t0 = Date.now(), T = createTranscoder(app, (e) => {
      if (e.done) { let ix = null; try { ix = require("./vlp/engine/dxvpost.js").movIndex(e.out); } catch (er) { /* */ }
        res({ ok: !!(ix && ix.gpu && ix.fourcc === "HapY" && ix.w === 1280 && ix.h === 720 && ix.count === 50), fourcc: ix && ix.fourcc, w: ix && ix.w, h: ix && ix.h, count: ix && ix.count, ms: Date.now() - t0, ffmpeg: ff }); }
      else if (e.error) res({ ok: false, why: e.error, ffmpeg: ff });
    });
    T.start({ id: "st", src, fmt: "auto" });
    setTimeout(() => res({ ok: false, why: "долго" }), timeoutMs);
  });
}
module.exports = { createTranscoder, ffmpegPath, probe, selfTest };
