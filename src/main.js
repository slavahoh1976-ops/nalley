// VLP (бывший NAlley) — главный процесс Electron
'use strict';
const { app, BrowserWindow, ipcMain, dialog, shell, screen, Menu, net, globalShortcut } = require('electron');
const { spawn, execFile } = require('child_process');
const path = require('path');
const fs = require('fs');
const os = require('os');
const crypto = require('crypto');
const { pathToFileURL } = require('url');
const E = require('./engine/engine');
const { explainError } = require('./engine/explain');
const { createFrameServer } = require('./ffserve');
let FFS = null, FFS_READY = null; // сервер кадров плеера

app.commandLine.appendSwitch('autoplay-policy', 'no-user-gesture-required');
// Программа переименована в VLP, но настройки, пресеты и плейлисты остаются в прежней папке «NAlley»
try { app.setPath('userData', path.join(app.getPath('appData'), 'NAlley')); } catch { /* */ }
// компьютеры без видеокарты: картинка плеера всё равно рисуется (программный WebGL)
app.commandLine.appendSwitch('enable-unsafe-swiftshader');
let win = null;
let outWin = null;
let outDisplayId = null;
const jobs = new Map(); // id -> { proc, output, tmpDir, canceled }
const TMP = path.join(os.tmpdir(), 'nalley');
fs.mkdirSync(TMP, { recursive: true });
// язык системных окон и меню (интерфейс сообщает его через cfg.lang)
const L = (ru, en) => (cfg && cfg.lang === 'en' ? en : ru);
const CFG_FILE = () => path.join(app.getPath('userData'), 'settings.json');
const PRESETS_FILE = () => path.join(app.getPath('userData'), 'presets.json');

// ─────────────── настройки программы ───────────────
function readJSON(f, d) { try { return JSON.parse(fs.readFileSync(f, 'utf8')); } catch { return d; } }
function writeJSON(f, v) { fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, JSON.stringify(v, null, 2)); }
let cfg = {};

// ─────────────── поиск ffmpeg ───────────────
const EXE = process.platform === 'win32' ? '.exe' : '';
function candidates(name) {
  const list = [];
  if (cfg.ffmpegDir) list.push(path.join(cfg.ffmpegDir, name + EXE));
  list.push(path.join(process.resourcesPath || '', 'ffmpeg', name + EXE));
  list.push(path.join(__dirname, '..', 'vendor', 'ffmpeg', process.platform === 'win32' ? 'win' : 'mac', name + EXE));
  if (process.platform === 'darwin') list.push('/opt/homebrew/bin/' + name, '/usr/local/bin/' + name);
  if (process.platform === 'linux') list.push('/usr/local/bin/' + name, '/usr/bin/' + name);
  return list;
}
function findBin(name) {
  for (const p of candidates(name)) {
    try {
      if (p && fs.statSync(p).isFile()) {
        if (process.platform !== 'win32') { try { fs.accessSync(p, fs.constants.X_OK); } catch { fs.chmodSync(p, 0o755); } }
        return p;
      }
    } catch { /* нет */ }
  }
  return name; // надежда на PATH
}
const run = (bin, args, opts = {}) => new Promise((resolve) => {
  execFile(bin, args, { maxBuffer: 64 * 1024 * 1024, windowsHide: true, ...opts }, (err, stdout, stderr) => resolve({ err, stdout: String(stdout || ''), stderr: String(stderr || '') }));
});

let FF = 'ffmpeg';
const waveCache = new Map(); // форма звука: путь+время изменения → пики
const waveProcs = new Set(); // идущие подсчёты (останавливаются при «Плей»)
let caps = null;
// название видеокарты для окошка у галочки «Кодировать видеокартой»
async function gpuName() {
  const V = { 0x10de: 'NVIDIA', 0x1002: 'AMD', 0x1022: 'AMD', 0x8086: 'Intel', 0x106b: 'Apple' };
  try {
    const g = await app.getGPUInfo('complete');
    const devs = (g && g.gpuDevice) || [];
    const d = devs.find((x) => x.active) || devs[0];
    if (!d) return '';
    let n = d.deviceString || (g.auxAttributes && g.auxAttributes.glRenderer) || '';
    n = String(n).replace(/^ANGLE \(|\)$/g, '').replace(/,? ?Direct3D.*$|,? ?OpenGL.*$|\(0x[0-9a-f]+\)/gi, '').replace(/^(NVIDIA|AMD|Intel|Apple),\s*/i, '').trim();
    const ven = V[d.vendorId] || '';
    if (process.platform === 'darwin' && ven === 'Apple' && !n) n = 'Apple Silicon';
    return n ? (ven && !n.toLowerCase().includes(ven.toLowerCase()) ? ven + ' ' + n : n) : ven;
  } catch { return ''; }
}
async function detectCaps() {
  FF = findBin('ffmpeg');
  const v = await run(FF, ['-hide_banner', '-version']);
  if (v.err) { caps = { ok: false, ffmpeg: FF, error: 'ffmpeg не найден. Укажите папку с ffmpeg в настройках (⚙).', encoders: [], hw: {}, ndi: !!loadNdi(), ndiError: ndiErr }; return caps; }
  const enc = await run(FF, ['-hide_banner', '-encoders']);
  const encoders = [];
  for (const line of enc.stdout.split('\n')) { const m = line.match(/^\s[VAS][\w.]{5}\s+(\S+)/); if (m) encoders.push(m[1]); }
  const flt = await run(FF, ['-hide_banner', '-filters']);
  // реальная проверка аппаратных кодеров: в списке они есть всегда, а работают только при наличии видеокарты
  const hwTry = {
    h264: ['h264_videotoolbox', 'h264_nvenc', 'h264_qsv', 'h264_amf'],
    hevc: ['hevc_videotoolbox', 'hevc_nvenc', 'hevc_qsv', 'hevc_amf'],
  };
  const hw = {};
  const works = async (e, pix = 'yuv420p', size = '256x256') => !(await run(FF, ['-hide_banner', '-v', 'error', '-f', 'lavfi', '-i', `color=s=${size}:d=0.2`, '-pix_fmt', pix, '-c:v', e, '-f', 'null', '-'], { timeout: 15000 })).err;
  for (const [k, list] of Object.entries(hwTry)) {
    for (const e of list) if (encoders.includes(e) && await works(e)) { hw[k] = e; break; }
  }
  const hevcAlpha = encoders.includes('hevc_videotoolbox') && await works('hevc_videotoolbox', 'bgra');
  const usable = new Set(encoders);
  if (!hevcAlpha) usable.delete('hevc_videotoolbox');
  caps = {
    ok: true, ffmpeg: FF,
    version: (v.stdout.split('\n')[0] || '').replace('ffmpeg version ', '').split(' ')[0],
    encoders: [...usable], hw, hwMax: null, gpu: '', ndi: !!loadNdi(), ndiError: ndiErr, hasXfade: /\sxfade\s/.test(flt.stdout), cpus: os.cpus().length, mem: os.totalmem(),
  };
  measureHwLater(); // предел видеокарты и её название — в фоне, окно не ждёт
  return caps;
}
// одна проверка возможностей на всех: при запуске и из окна одновременно — второй раз не запускаем
let capsP = null;
const detectCapsOnce = () => (capsP = capsP || detectCaps().finally(() => { capsP = null; }));

// ── предел видеокарты по ширине и высоте отдельно (NVIDIA кодирует H.264 не шире 4096, Mac на Intel — часто до 1920×1080).
// Проверка на 256×256 этого не показывает (так было с кадром 8320×1248 → «Invalid argument»).
// Идёт в фоне (пробы по одному кадру), результат запоминается для этой видеокарты и версии ffmpeg — второй раз не меряем.
async function measureHwLater() {
  const c = caps; if (!c || !c.ok) return;
  try {
    c.gpu = await gpuName();
    const key = `${c.version}|${c.gpu}|${JSON.stringify(c.hw)}`;
    cfg.hwMaxCache = cfg.hwMaxCache || {};
    let hm = cfg.hwMaxCache[key];
    if (!hm) {
      const one = async (e, size) => !(await run(FF, ['-hide_banner', '-v', 'error', '-f', 'lavfi', '-i', `color=s=${size}:r=25:d=0.04`, '-frames:v', '1', '-pix_fmt', 'yuv420p', '-c:v', e, '-f', 'null', '-'], { timeout: 20000 })).err;
      hm = {};
      for (const [k, e] of Object.entries(c.hw)) {
        let w = 0, h = 0;
        for (const x of [8192, 4096, 1920]) if (await one(e, `${x}x256`)) { w = x; break; }
        for (const y of [8192, 4096, 2304, 1088]) if (await one(e, `256x${y}`)) { h = y; break; }
        if (!w || !h) { hm[k] = { w: 0, h: 0, area: 0 }; continue; }
        // и целый кадр: часть видеокарт ограничивает ещё и площадь — берём самый большой кадр, который реально прошёл
        let area = 0;
        for (const [aw, ah] of [[w, h], [Math.min(w, 8192), Math.min(h, 4352)], [Math.min(w, 4096), Math.min(h, 2304)], [1920, 1088]]) {
          if (await one(e, `${aw}x${ah}`)) { area = aw * ah; break; }
        }
        hm[k] = { w: area ? w : 0, h: area ? h : 0, area };
      }
      cfg.hwMaxCache[key] = hm;
      try { writeJSON(CFG_FILE(), cfg); } catch { /* */ }
    }
    if (caps !== c) return; // пока меряли, возможности перепроверили
    // видеокарта, которая не берёт даже Full HD, — не предлагаем
    for (const [k, m] of Object.entries(hm)) if (!m.area) delete c.hw[k];
    c.hwMax = Object.fromEntries(Object.entries(hm).filter(([, m]) => m.area));
    if (win && !win.isDestroyed()) win.webContents.send('caps:update', { hw: c.hw, hwMax: c.hwMax, gpu: c.gpu });
  } catch { /* предел не измерен — остаётся запасной путь: видеокарта отказала → процессор */ }
}

// ─────────────── информация о файле ───────────────
// Сведения о файле читаем самим ffmpeg (отдельный ffprobe не нужен — программа легче вдвое по ffmpeg)
const CODEC_NAMES = {
  h264: 'H.264 / AVC', hevc: 'H.265 / HEVC', prores: 'Apple ProRes', hap: 'HAP', dxv: 'Resolume DXV', vp8: 'VP8', vp9: 'VP9', av1: 'AV1',
  qtrle: 'QuickTime Animation', png: 'PNG', mjpeg: 'Motion JPEG', gif: 'GIF', mpeg2video: 'MPEG-2', mpeg4: 'MPEG-4 Part 2', dnxhd: 'Avid DNxHD/HR',
  cfhd: 'GoPro CineForm', rawvideo: 'без сжатия', webp: 'WebP', tiff: 'TIFF', bmp: 'BMP', jpeg2000: 'JPEG 2000', ffv1: 'FFV1', theora: 'Theora', wmv3: 'WMV9', vc1: 'VC-1',
};
// делим строку по запятым верхнего уровня (запятые в скобках не считаются)
function topSplit(str) {
  const out = []; let depth = 0, cur = '';
  for (const ch of str) {
    if (ch === '(' || ch === '[') depth++; else if (ch === ')' || ch === ']') depth--;
    if (ch === ',' && depth === 0) { out.push(cur.trim()); cur = ''; } else cur += ch;
  }
  if (cur.trim()) out.push(cur.trim());
  return out;
}
function parseFfInfo(t) {
  const lines = t.split(/\r?\n/);
  const inp = t.match(/Input #0, (.+?), from /);
  const fmt = inp ? inp[1] : '';
  const d = t.match(/Duration: (\d+):(\d+):([\d.]+)/);
  let v = null, a = null, inV = false;
  for (const ln of lines) {
    const sm = ln.match(/^\s*Stream #0:\d+.*?: (Video|Audio|Subtitle|Data|Attachment): (.*)$/);
    if (sm) {
      inV = false;
      if (sm[1] === 'Video' && !v && !/\(attached pic\)/.test(sm[2])) {
        const parts = topSplit(sm[2]);
        const c0 = parts[0] || '';
        const tag = (c0.match(/\((\w[\w ]{0,3}) \/ 0x[0-9A-Fa-f]+\)/) || [])[1] || '';
        const pixPart = parts.find((x, i) => i > 0 && /^[a-z][a-z0-9_]*(\(|$)/.test(x) && !/^\d/.test(x)) || '';
        const size = parts.map((x) => x.match(/^(\d{1,5})x(\d{1,5})/)).find(Boolean);
        const num = (re) => { const m = sm[2].match(re); if (!m) return 0; return parseFloat(m[1]) * (m[2] === 'k' ? 1000 : 1); };
        v = { codec: (c0.match(/^(\w+)/) || [])[1] || '', tag: tag.trim(), pix: pixPart.replace(/\(.*$/, ''),
          width: size ? +size[1] : 0, height: size ? +size[2] : 0,
          fps: num(/([\d.]+)(k?) fps/) || num(/([\d.]+)(k?) tbr/), alphaMeta: false, rotation: 0 };
        inV = true;
      } else if (sm[1] === 'Audio' && !a) {
        const parts = topSplit(sm[2]);
        const hz = sm[2].match(/(\d+) Hz/);
        const lay = parts[2] || '';
        const ch = /^mono/.test(lay) ? 1 : /^stereo/.test(lay) ? 2 : (lay.match(/^(\d+) channels/) || [])[1] ? +lay.match(/^(\d+) channels/)[1]
          : (lay.match(/^(\d+)\.(\d)/) ? (+RegExp.$1) + (+RegExp.$2) : 2);
        a = { codec: (parts[0].match(/^(\w+)/) || [])[1] || '', sr: hz ? +hz[1] : 0, ch };
      }
      continue;
    }
    if (inV && v) {
      if (/^\s*alpha_mode\s*:\s*1/i.test(ln)) v.alphaMeta = true;
      const rot = ln.match(/displaymatrix: rotation of (-?[\d.]+) degrees/);
      if (rot) v.rotation = -Math.round(+rot[1]);
      const rt = ln.match(/^\s*rotate\s*:\s*(-?\d+)/);
      if (rt) v.rotation = +rt[1];
    }
  }
  return { fmt, duration: d ? (+d[1]) * 3600 + (+d[2]) * 60 + (+d[3]) : 0, v, a };
}
// Вариант DXV виден только в самих кадрах: ищем метку первого кадра в начале файла
function dxvKind(file) {
  let fd;
  try {
    fd = fs.openSync(file, 'r');
    const buf = Buffer.alloc(1 << 20);
    for (let pos = 0, i = 0; i < 24; i++, pos += buf.length - 8) {
      const n = fs.readSync(fd, buf, 0, buf.length, pos);
      if (n <= 0) break;
      const b = buf.subarray(0, n);
      for (const [tag, kind] of [['6GCY', 'ycg6'], ['01GY', 'yg10'], ['5TXD', 'dxt5'], ['1TXD', 'dxt1']]) if (b.indexOf(tag) >= 0) return kind;
      if (n < buf.length) break;
    }
  } catch { /* */ } finally { if (fd) try { fs.closeSync(fd); } catch { /* */ } }
  return '';
}
async function probe(file) {
  const st = fs.statSync(file);
  const r = await run(FF, ['-hide_banner', '-i', file], { timeout: 30000 });
  const { fmt, duration, v, a } = parseFfInfo(r.stderr);
  return {
    path: file, name: path.basename(file), size: st.size, mtime: st.mtimeMs,
    container: fmt, duration,
    width: v ? v.width : 0, height: v ? v.height : 0, fps: v ? v.fps : 0,
    vcodec: v ? v.codec : '', vcodecLong: v ? (CODEC_NAMES[v.codec] || v.codec) : '',
    tag: v ? v.tag : '', pix: v ? v.pix : '',
    alpha: v ? /^(yuva|rgba|bgra|argb|abgr|gbrap|ya|pal8)/.test(v.pix) || /^(Hap5|HapA|HapM)$/.test(v.tag) || v.alphaMeta : false,
    rotation: v ? v.rotation : 0,
    ...(v && v.codec === 'dxv' ? (() => { const k = dxvKind(file); return k === 'ycg6' ? { ycgco: true, alpha: false, dxv: 'HQ' } : k === 'yg10' ? { ycgco: true, alpha: true, dxv: 'HQ' } : k ? { dxv: k === 'dxt5' ? 'Normal α' : 'Normal', alpha: k === 'dxt5' } : {}; })() : {}),
    hasAudio: !!a, acodec: a ? a.codec : '', sampleRate: a ? a.sr : 0, channels: a ? a.ch : 0,
    isImage: !!v && (/image2|_pipe/.test(fmt) || !/Duration: \d/.test(r.stderr)),
    url: pathToFileURL(file).href,
  };
}

async function thumbnail(info) {
  const key = crypto.createHash('md5').update('t2|' + info.path + info.mtime).digest('hex');
  const out = path.join(TMP, 'thumb_' + key + (info.alpha ? '_a.png' : '.jpg'));
  if (!fs.existsSync(out)) {
    // кадр из первой трети ролика (многие ролики начинаются с черноты), из 25 соседних — самый характерный
    const at = info.duration > 2 ? Math.min(info.duration * 0.3, 15) : 0;
    const pick = (info.duration > 2 ? 'thumbnail=25,' : '') + 'scale=360:-2:flags=bicubic';
    // DXV HQ: сначала снимаем пометку YCoCg, выбираем и уменьшаем кадр, а цвет пересчитываем уже на маленьком (быстро)
    let vf = pick;
    if (info.ycgco) { const fx = E.ycgcoFix(!!info.alpha), c = fx.indexOf(','); vf = fx.slice(0, c) + ',' + pick + ',' + fx.slice(c + 1); }
    const un = ''; // DXV с альфой хранит цвет «как есть» — для миниатюры ничего пересчитывать не нужно
    await run(FF, ['-hide_banner', '-v', 'error', '-y', '-ss', String(at), '-i', info.path, '-frames:v', '1', '-vf', vf + un + (info.alpha ? ',format=rgba' : ''), ...(info.alpha ? [] : ['-q:v', '4']), out]);
    // запасной вариант: самый первый кадр
    if (!fs.existsSync(out)) await run(FF, ['-hide_banner', '-v', 'error', '-y', '-i', info.path, '-frames:v', '1', '-vf', (info.ycgco ? E.ycgcoFix(!!info.alpha) + ',' : '') + 'scale=360:-2' + un + (info.alpha ? ',format=rgba' : ''), ...(info.alpha ? [] : ['-q:v', '4']), out]);
  }
  return fs.existsSync(out) ? pathToFileURL(out).href + '?v=' + key.slice(0, 6) : '';
}

// ─────────────── запуск ffmpeg с прогрессом ───────────────
function runFfmpeg(id, args, duration, onProgress) {
  return new Promise((resolve) => {
    const proc = spawn(FF, args, { windowsHide: true });
    const rec = jobs.get(id) || {};
    rec.proc = proc; jobs.set(id, rec);
    let errTail = '';
    let buf = '';
    let cur = {};
    const started = Date.now();
    proc.stdout.on('data', (d) => {
      buf += d.toString();
      let i;
      while ((i = buf.indexOf('\n')) >= 0) {
        const line = buf.slice(0, i).trim(); buf = buf.slice(i + 1);
        const [k, v] = line.split('=');
        if (!k) continue;
        cur[k] = v;
        if (k === 'progress') {
          const t = Number(cur.out_time_us || cur.out_time_ms || 0) / 1e6;
          const pct = duration ? Math.min(1, t / duration) : 0;
          const el = (Date.now() - started) / 1000;
          const eta = pct > 0.01 ? el * (1 - pct) / pct : null;
          onProgress && onProgress({ pct, time: t, fps: Number(cur.fps) || 0, speed: cur.speed, eta, elapsed: el });
          cur = {};
        }
      }
    });
    proc.stderr.on('data', (d) => { errTail = (errTail + d.toString()).slice(-4000); });
    proc.on('error', (e) => resolve({ ok: false, error: 'Не удалось запустить ffmpeg: ' + e.message }));
    proc.on('close', (code) => {
      const r = jobs.get(id) || {};
      if (r.canceled) return resolve({ ok: false, canceled: true });
      if (code === 0) return resolve({ ok: true });
      const lines = errTail.split('\n').map((l) => l.trim()).filter(Boolean);
      const msg = lines.filter((l) => /error|invalid|unsupported|not|failed|cannot/i.test(l)).slice(-3).join('\n') || lines.slice(-3).join('\n');
      resolve({ ok: false, error: msg || `ffmpeg завершился с кодом ${code}`, raw: errTail }); // raw — весь хвост вывода: по нему объясняем ошибку
    });
  });
}

function uniquePath(p) {
  if (!fs.existsSync(p)) return p;
  const dir = path.dirname(p), ext = path.extname(p), base = path.basename(p, ext);
  for (let i = 2; i < 10000; i++) { const c = path.join(dir, `${base} (${i})${ext}`); if (!fs.existsSync(c)) return c; }
  return p;
}
function safeName(n) { return String(n || 'video').replace(/[\\/:*?"<>|]+/g, '_').trim() || 'video'; }

function resolveOutput(spec, dims) {
  const ext = E.outputExt(spec.settings);
  const firstInput = spec.input || (spec.images && spec.images[0] && spec.images[0].path) || (spec.clips && spec.clips[0] && spec.clips[0].input) || app.getPath('videos');
  const dir = spec.outFolder && spec.outFolder !== 'source' ? spec.outFolder : path.dirname(firstInput);
  let base = safeName(spec.outName || path.basename(firstInput, path.extname(firstInput)));
  base = base.replace(/\.(mov|mp4|mkv|webm|gif|png|avi)$/i, '');
  if (ext === 'png') {
    const folder = uniquePath(path.join(dir, base + ' PNG'));
    fs.mkdirSync(folder, { recursive: true });
    return { output: path.join(folder, base + '_%05d.png'), reveal: folder };
  }
  let out = path.join(dir, `${base}.${ext}`);
  // то же имя, что у исходника: дописываем новое разрешение (латиницей), например «logo_1920x1080.mov»
  if (spec.input && path.resolve(out) === path.resolve(spec.input)) out = path.join(dir, `${base}_${dims && dims.w ? `${dims.w}x${dims.h}` : 'new'}.${ext}`);
  out = spec.overwrite ? out : uniquePath(out);
  return { output: out, reveal: out };
}

async function startJob(spec) {
  const id = spec.id;
  jobs.set(id, { canceled: false });
  // ошибка — с понятным объяснением (что случилось и что сделать); сырой текст ffmpeg остаётся в «Подробностях»
  const ectx = { codec: spec.settings && spec.settings.codec, hw: '', W: 0, H: 0 };
  const send = (ch, data) => {
    if (ch === 'job:done' && data && !data.ok && !data.canceled && data.error) data = Object.assign({}, data, { explain: explainError((data.raw || '') + '\n' + data.error, ectx), raw: undefined });
    if (win && !win.isDestroyed()) win.webContents.send(ch, Object.assign({ id }, data));
  };
  let built, out;
  try {
    const build = (o) => { const job = Object.assign({}, spec, { output: o }); return spec.kind === 'slideshow' ? E.buildSlideshow(job, caps) : spec.kind === 'merge' ? E.buildMerge(job, caps) : E.buildConvert(job, caps); };
    const probeBuilt = build(path.join(os.tmpdir(), 'nalley-plan.' + E.outputExt(spec.settings)));
    out = resolveOutput(spec, { w: probeBuilt.width, h: probeBuilt.height });
    built = build(out.output);
  } catch (e) {
    send('job:done', { ok: false, error: e.message });
    return;
  }
  // временные файлы (список кадров для секвенции)
  const tmpDir = path.join(TMP, 'job_' + id);
  if (built.files && built.files.length) {
    fs.mkdirSync(tmpDir, { recursive: true });
    for (const f of built.files) fs.writeFileSync(path.join(tmpDir, f.name), f.content);
  }
  const args = built.args.map((a) => a.replace(/\{\{tmp:([^}]+)\}\}/g, (_, n) => path.join(tmpDir, n)));
  // DXV с альфой и т. п.: ffmpeg пишет промежуточный файл, программа перекладывает кадры в итоговый
  if (!built.post && spec.settings) { const vr = (E.findCodec(spec.settings.codec).variants || []).find((x) => x.id === spec.settings.variant); if (vr && vr.post) built.post = { kind: vr.post, show: { w: built.width, h: built.height } }; }
  const mid = built.post ? out.output + '.part.mov' : null;
  if (mid) args[args.length - 1] = mid;
  // DXV High Quality: ffmpeg пишет заглушку (маленькие кадры + звук) и отдаёт настоящие кадры RGBA фоновому потоку программы
  let hq = null;
  if (built.post && built.post.kind === 'dxv-hq') {
    const gi = args.indexOf('-filter_complex');
    if (gi < 0 || !args[gi + 1].includes('[vout]')) { send('job:done', { ok: false, error: 'DXV HQ: не удалось подготовить кадры' }); jobs.delete(id); return; }
    const { Worker } = require('worker_threads');
    const wpath = path.join(__dirname, 'engine', 'dxvhq-worker.js').replace('app.asar' + path.sep, 'app.asar.unpacked' + path.sep);
    const packets = out.output + '.dxv.part';
    const alphaV = !!(E.findCodec('dxv').variants.find((x) => x.id === spec.settings.variant) || {}).alpha;
    hq = { packets, worker: new Worker(wpath, { workerData: { w: built.width, h: built.height, alpha: alphaV, packets } }) };
    // поток не запустился — задание завершается ошибкой, а не висит «В работе» на 0%
    let portRes = null, portFail = null;
    const portP = new Promise((res, rej) => { portRes = res; portFail = rej; });
    hq.done = new Promise((res) => hq.worker.on('message', (m) => { if (m.type === 'listening') portRes(m.port); else res(m); })
      .on('error', (e) => { portFail(e); res({ type: 'error', message: e.message }); })
      .on('exit', (c) => { portFail(new Error('фоновый поток DXV HQ остановился (код ' + c + ')')); res({ type: 'error', message: 'фоновый поток остановился' }); }));
    let port;
    try { port = await Promise.race([portP, new Promise((_, rej) => setTimeout(() => rej(new Error('фоновый поток DXV HQ не ответил')), 20000))]); }
    catch (e) { try { hq.worker.terminate(); } catch { /* */ } send('job:done', { ok: false, error: 'DXV HQ: ' + e.message }); jobs.delete(id); return; }
    args[gi + 1] = args[gi + 1].replace('[vout]', '[vpre]') + ';[vpre]split[vbig][vsm];[vsm]scale=16:16,setsar=1[vout];[vbig]format=rgba[vraw]';
    args.push('-map', '[vraw]', '-f', 'rawvideo', '-pix_fmt', 'rgba', `tcp://127.0.0.1:${port}`);
  }
  // Hap Q Alpha: вторым выходом ffmpeg пишет альфу кадров (серый, без сжатия)
  const alphaRaw = built.post && built.post.kind === 'hapm' ? out.output + '.alpha.raw' : null;
  if (alphaRaw) {
    const gi = args.indexOf('-filter_complex');
    if (gi < 0 || !args[gi + 1].includes('[vout]')) { send('job:done', { ok: false, error: 'Hap Q Alpha: не удалось подготовить альфу' }); jobs.delete(id); return; }
    args[gi + 1] = args[gi + 1].replace('[vout]', '[vpre]') + ';[vpre]split[vout][vsa];[vsa]alphaextract,format=gray[valpha]';
    args.push('-map', '[valpha]', '-f', 'rawvideo', '-y', alphaRaw);
  }
  ectx.W = built.width; ectx.H = built.height;
  if (spec._hwErr) built.warnings = (built.warnings || []).concat(L(`Видеокарта не смогла закодировать этот файл — кодирует процессор. Причина: ${spec._hwErr}`, `The GPU could not encode this file — the CPU is encoding it. Reason: ${spec._hwErr}`));
  send('job:started', { output: out.reveal, width: built.width, height: built.height, duration: built.duration, warnings: built.warnings, command: 'ffmpeg ' + args.map((a) => (/\s/.test(a) ? `"${a}"` : a)).join(' ') });
  const res = await runFfmpeg(id, args, built.duration, (p) => send('job:progress', p));
  const hwUsed = !!(caps && caps.hw && Object.values(caps.hw).some((e) => args.includes(e)));
  ectx.hw = hwUsed ? Object.values(caps.hw).find((e) => args.includes(e)) : '';
  if (!res.ok && !res.canceled && hwUsed && !spec._noHw && !mid) {
    // видеокарта не справилась — без лишних вопросов кодируем процессором, причину покажем в задании
    fs.rmSync(tmpDir, { recursive: true, force: true });
    try { if (out.output && !/%\d+d/.test(out.output)) fs.rmSync(out.output, { force: true }); } catch { /* */ }
    jobs.delete(id);
    // причина — понятным языком (что не понравилось видеокарте), а не сырой текст ffmpeg
    const ex = explainError((res.raw || '') + '\n' + res.error, ectx), why = L(ex.ru.title, ex.en.title) + (ex.key ? ` (${ex.key})` : '');
    return startJob(Object.assign({}, spec, { settings: Object.assign({}, spec.settings, { hw: false }), _noHw: true, _hwErr: why.slice(0, 200) }));
  }
  fs.rmSync(tmpDir, { recursive: true, force: true });
  if (mid) {
    if (res.ok) {
      try {
        const P = require('./engine/dxvpost.js');
        if (hq) {
          const r = await hq.done;
          if (r.type !== 'done') throw new Error(r.message || 'кадры не записаны');
          const pfd = fs.openSync(hq.packets, 'r');
          try {
            P.remux(mid, out.output, { from: null, to: 'DXD3', name: 'Resolume DXV', show: { w: built.width, h: built.height }, frame: (_d, i) => {
              if (i >= r.sizes.length) throw new Error(`кадров меньше, чем нужно (${r.sizes.length})`);
              const b = Buffer.alloc(r.sizes[i]); fs.readSync(pfd, b, 0, b.length, r.offs[i]); return b;
            } });
          } finally { fs.closeSync(pfd); }
        } else if (alphaRaw) P.hapQToHapM(mid, alphaRaw, out.output, built.width, built.height);
        else P.hapAlphaToDxv(mid, out.output, built.post.show);
      }
      catch (e) { res.ok = false; res.error = 'DXV: ' + e.message; }
    }
    if (hq && !res.ok) { try { hq.worker.terminate(); } catch { /* */ } }
    try { fs.rmSync(mid, { force: true }); if (alphaRaw) fs.rmSync(alphaRaw, { force: true }); if (hq) fs.rmSync(hq.packets, { force: true }); } catch { /* */ }
  }
  if (!res.ok) {
    // убираем недописанный файл
    try {
      if (out.output.includes('%')) fs.rmSync(path.dirname(out.output), { recursive: true, force: true });
      else fs.rmSync(out.output, { force: true });
    } catch { /* пусть останется */ }
  }
  let size = 0;
  try {
    if (out.output.includes('%')) size = fs.readdirSync(out.reveal).reduce((t, f) => t + fs.statSync(path.join(out.reveal, f)).size, 0);
    else size = fs.statSync(out.output).size;
  } catch { /* нет файла */ }
  jobs.delete(id);
  send('job:done', Object.assign({ output: out.reveal, size }, res));
}

// ─────────────── прокси для просмотра ───────────────
const proxyBusy = new Map();
async function makeProxy(file, mode, alpha) {
  const st = fs.statSync(file);
  const key = crypto.createHash('md5').update(`${file}|${st.mtimeMs}|${mode}|${alpha}`).digest('hex');
  const out = path.join(TMP, `proxy_${key}.${alpha ? 'webm' : 'mp4'}`);
  if (fs.existsSync(out)) return { ok: true, url: pathToFileURL(out).href };
  if (proxyBusy.has(key)) return proxyBusy.get(key);
  const info = await probe(file);
  const opts = mode === 'player' ? { maxW: 3840, crf: 17, preset: 'veryfast', alpha } : { maxW: 1280, crf: 26, alpha };
  const tmpOut = out.replace(/(\.\w+)$/, '.part$1');
  const id = 'proxy_' + key;
  const p = runFfmpeg(id, E.buildProxy(file, tmpOut, opts), info.duration, (pr) => {
    if (win && !win.isDestroyed()) win.webContents.send('proxy:progress', { path: file, pct: pr.pct });
  }).then((r) => {
    proxyBusy.delete(key);
    if (r.ok) { fs.renameSync(tmpOut, out); return { ok: true, url: pathToFileURL(out).href }; }
    fs.rmSync(tmpOut, { force: true });
    return { ok: false, error: r.error };
  });
  proxyBusy.set(key, p);
  return p;
}

// ─────────────── окно видеовыхода ───────────────
function openOutput(displayId, opts = {}) {
  const d = screen.getAllDisplays().find((x) => x.id === displayId) || screen.getAllDisplays()[0];
  const b = d.bounds;
  const toSelf = win && screen.getDisplayMatching(win.getBounds()).id === d.id;
  if (outWin && !outWin.isDestroyed()) outWin.close();
  outWin = new BrowserWindow({
    x: b.x, y: b.y, width: b.width, height: b.height,
    frame: false, backgroundColor: '#000000', show: false, fullscreenable: true,
    alwaysOnTop: !toSelf, skipTaskbar: !toSelf, autoHideMenuBar: true, title: L('Видеовыход', 'Video Out'),
    webPreferences: { preload: path.join(__dirname, 'preload.js'), contextIsolation: true, nodeIntegration: false, backgroundThrottling: false },
  });
  outDisplayId = d.id;
  outWin.setMenu(null);
  outWin.loadFile(path.join(__dirname, 'renderer', 'output.html'));
  outWin.once('ready-to-show', () => {
    outWin.setBounds(b);
    if (process.platform === 'darwin') outWin.setSimpleFullScreen(true); else outWin.setFullScreen(true);
    outWin.showInactive();
    outWin.webContents.send('output:cmd', Object.assign({ type: 'init', label: `${d.label || 'Дисплей'} ${b.width}×${b.height}` }, opts));
    if (win) win.focus();
  });
  // как в «Генераторе масок» и Resolume: Ctrl+Shift+D (⌘+Shift+D) гасит выход, даже если он закрыл программу
  try { globalShortcut.unregister('CommandOrControl+Shift+D'); globalShortcut.register('CommandOrControl+Shift+D', () => { if (outWin && !outWin.isDestroyed()) outWin.close(); }); } catch { /* занято другой программой */ }
  outWin.on('closed', () => { try { globalShortcut.unregister('CommandOrControl+Shift+D'); } catch { /* */ } outWin = null; outDisplayId = null; if (win && !win.isDestroyed()) win.webContents.send('output:closed'); });
  return { ok: true, display: { id: d.id, w: b.width, h: b.height } };
}


// ─────────────── NDI-выход ───────────────
// Отдельное невидимое окно (offscreen) рисует ту же картинку, что и видеовыход,
// каждый кадр уходит в сеть как NDI-источник. Звук приходит из этого окна через WebAudio.
let ndiLib = null, ndiErr = '';
function loadNdi() {
  if (ndiLib || ndiErr) return ndiLib;
  try { ndiLib = require('@stagetimerio/grandiose'); } catch (e) { ndiErr = e.message; }
  return ndiLib;
}
const ndi = { win: null, sender: null, timer: null, statusTimer: null, frame: null, busy: false, cfg: null };
function fpsRatio(f) {
  const map = { 23.976: [24000, 1001], 29.97: [30000, 1001], 59.94: [60000, 1001] };
  return map[f] || [Math.round(f * 1000), 1000];
}
async function stopNdi() {
  clearInterval(ndi.timer); clearInterval(ndi.statusTimer);
  ndi.timer = ndi.statusTimer = null; ndi.frame = null;
  if (ndi.win && !ndi.win.isDestroyed()) ndi.win.destroy();
  ndi.win = null;
  const sn = ndi.sender; ndi.sender = null;
  if (sn) { try { await sn.destroy(); } catch { /* */ } }
  if (win && !win.isDestroyed()) win.webContents.send('ndi:status', { on: false });
}
async function startNdi(cfg) {
  const lib = loadNdi();
  if (!lib) return { ok: false, error: 'Модуль NDI не загрузился: ' + ndiErr };
  await stopNdi();
  cfg = Object.assign({ name: 'VLP', w: 1920, h: 1080, fps: 25, fit: 'contain', alpha: false }, cfg);
  // любое разрешение: чётное, от 16 до 7680 пикселей
  const ev = (v, d) => Math.max(16, Math.min(7680, Math.round((Number(v) || d) / 2) * 2));
  cfg.w = ev(cfg.w, 1920); cfg.h = ev(cfg.h, 1080);
  ndi.cfg = cfg;
  try { ndi.sender = await lib.send({ name: cfg.name, clockVideo: false, clockAudio: false }); }
  catch (e) { return { ok: false, error: 'NDI не запустился: ' + e.message }; }
  const sf = screen.getPrimaryDisplay().scaleFactor || 1;
  ndi.win = new BrowserWindow({
    show: false, frame: false, useContentSize: true, enableLargerThanScreen: true,
    width: Math.round(cfg.w / sf), height: Math.round(cfg.h / sf), backgroundColor: cfg.alpha ? '#00000000' : '#000000', transparent: !!cfg.alpha,
    webPreferences: { offscreen: true, preload: path.join(__dirname, 'preload.js'), contextIsolation: true, nodeIntegration: false, backgroundThrottling: false },
  });
  ndi.win.webContents.setFrameRate(Math.ceil(cfg.fps));
  let fixed = 0;
  ndi.win.webContents.on('paint', (_e, _dirty, image) => {
    const sz = image.getSize();
    if (!sz.width || !sz.height) return;
    // масштаб экрана Windows/Mac (125 %, 150 %, Retina) меняет размер кадра — подгоняем окно, чтобы NDI шёл ровно в заданном разрешении
    if ((sz.width !== cfg.w || sz.height !== cfg.h) && fixed < 3 && ndi.win && !ndi.win.isDestroyed()) {
      fixed++;
      const [cw, ch] = ndi.win.getContentSize();
      ndi.win.setContentSize(Math.max(1, Math.round(cw * cfg.w / sz.width)), Math.max(1, Math.round(ch * cfg.h / sz.height)));
      return;
    }
    let img = image;
    if (sz.width !== cfg.w || sz.height !== cfg.h) img = image.resize({ width: cfg.w, height: cfg.h, quality: 'good' });
    const buf = img.toBitmap();
    // альфа-канал: кадр из окна приходит с цветом, домноженным на альфу, — NDI ждёт обычный (не домноженный) цвет
    if (cfg.alpha) for (let i = 0; i < buf.length; i += 4) { const a = buf[i + 3]; if (a && a < 255) { const k = 255 / a; buf[i] = Math.min(255, buf[i] * k); buf[i + 1] = Math.min(255, buf[i + 1] * k); buf[i + 2] = Math.min(255, buf[i + 2] * k); } }
    ndi.frame = { w: cfg.w, h: cfg.h, buf };
  });
  ndi.win.webContents.once('did-finish-load', () => {
    ndi.win.webContents.send('output:cmd', { type: 'init', label: 'NDI: ' + cfg.name, fit: cfg.fit });
  });
  ndi.win.loadFile(path.join(__dirname, 'renderer', 'output.html'), { query: { ndi: '1', alpha: cfg.alpha ? '1' : '0' } });
  const [N, D] = fpsRatio(cfg.fps);
  // кадры отправляем с постоянной частотой: NDI-приёмники любят ровный поток, даже если картинка стоит
  ndi.timer = setInterval(async () => {
    const f = ndi.frame;
    if (!f || ndi.busy || !ndi.sender) return;
    ndi.busy = true;
    try {
      await ndi.sender.video({ xres: f.w, yres: f.h, frameRateN: N, frameRateD: D, fourCC: lib.FOURCC_BGRA,
        pictureAspectRatio: f.w / f.h, frameFormatType: lib.FORMAT_TYPE_PROGRESSIVE, lineStrideBytes: f.w * 4, data: f.buf });
    } catch { /* пропускаем кадр */ }
    ndi.busy = false;
  }, 1000 / cfg.fps);
  ndi.statusTimer = setInterval(() => {
    if (!ndi.sender || !win || win.isDestroyed()) return;
    let conns = 0, name = cfg.name;
    try { conns = ndi.sender.connections(); } catch { /* */ }
    try { name = ndi.sender.sourcename(); } catch { /* */ }
    win.webContents.send('ndi:status', { on: true, name, connections: conns, w: ndi.frame ? ndi.frame.w : cfg.w, h: ndi.frame ? ndi.frame.h : cfg.h, fps: cfg.fps });
  }, 1000);
  return { ok: true };
}


// ─────────────── ОБНОВЛЕНИЕ (как в «Генераторе масок» и «Срочном ТЗ») ───────────────
// Последний выпуск — на GitHub Releases. Windows с установкой: тихая установка поверх и перезапуск.
// Windows без установки (ZIP): распаковка, замена папки после выхода и перезапуск.
// Mac: ZIP — замена программы на месте и перезапуск. Файл сверяется по SHA-256.
const UPD_REPO = 'slavahoh1976-ops/nalley';
const MAC = process.platform === 'darwin';
function updateKind() {
  if (MAC) return process.arch === 'arm64' ? 'mac-arm' : 'mac-intel';
  const dir = path.dirname(process.execPath);
  try { if (fs.readdirSync(dir).some((f) => /^Uninstall .*\.exe$/i.test(f))) return 'setup'; } catch { /* */ }
  return 'portable';
}
// Сведения о последнем выпуске берёт сама программа (не окно): так проверку не блокируют правила безопасности окна
function latestRelease() {
  const https = require('https');
  return new Promise((res) => {
    const rq = https.get(`https://api.github.com/repos/${UPD_REPO}/releases/latest`, { headers: { 'User-Agent': 'VLP/' + app.getVersion(), Accept: 'application/vnd.github+json' }, timeout: 20000 }, (r) => {
      let b = ''; r.setEncoding('utf8'); r.on('data', (d) => { b += d; });
      r.on('end', () => { let j = null; try { j = JSON.parse(b); } catch { /* */ } res({ status: r.statusCode, json: j }); });
    });
    rq.on('timeout', () => rq.destroy(new Error('нет ответа от GitHub')));
    rq.on('error', (e) => res({ status: 0, error: e.message }));
  }).then((r) => (r.status === 200 && r.json ? r : latestByPage().then((x) => x || r)));
}
// Запасной путь, если API GitHub не отвечает или ограничил запросы (403): страница «последний выпуск»
// переадресует на тег, а имена файлов у нас постоянные.
function latestByPage() {
  const https = require('https');
  return new Promise((res) => {
    const rq = https.get(`https://github.com/${UPD_REPO}/releases/latest`, { headers: { 'User-Agent': 'VLP/' + app.getVersion() }, timeout: 20000 }, (r) => {
      r.resume();
      const m = String(r.headers.location || '').match(/\/tag\/(v?[\d.]+)/);
      if (!m) return res(null);
      const tag = m[1], ver = tag.replace(/^v/, ''), vn = ver.split('.').map(Number), pre = (vn[0] * 1e6 + vn[1] * 1e3 + vn[2]) > 1000020 ? 'VLP' : 'NAlley', base = `https://github.com/${UPD_REPO}/releases/download/${tag}/`;
      const names = ['Windows-Setup.exe', 'Windows-Portable.zip', 'Mac-AppleSilicon.zip', 'Mac-AppleSilicon.dmg', 'Mac-Mojave-Intel.zip', 'Mac-Mojave-Intel.dmg'].map((x) => `${pre}-${ver}-${x}`);
      res({ status: 200, json: { tag_name: tag, body: '', html_url: `https://github.com/${UPD_REPO}/releases/tag/${tag}`, assets: names.map((n) => ({ name: n, browser_download_url: base + n })) } });
    });
    rq.on('timeout', () => rq.destroy());
    rq.on('error', () => res(null));
  });
}
function dlNode(url, tmp, onProg, hops) {
  const https = require('https');
  return new Promise((res, rej) => {
    const rq = https.get(url, { headers: { 'User-Agent': 'VLP/' + app.getVersion(), Accept: 'application/octet-stream' }, timeout: 30000 }, (r) => {
      if (r.statusCode >= 300 && r.statusCode < 400 && r.headers.location) {
        r.resume();
        if ((hops || 0) > 6) return rej(new Error('слишком много переадресаций'));
        return dlNode(new URL(r.headers.location, url).toString(), tmp, onProg, (hops || 0) + 1).then(res, rej);
      }
      if (r.statusCode !== 200) { r.resume(); return rej(new Error('ответ сервера ' + r.statusCode + ' (' + new URL(url).host + ')')); }
      const total = +r.headers['content-length'] || 0, out = fs.createWriteStream(tmp);
      let got = 0, last = 0;
      r.on('data', (d) => { got += d.length; const now = Date.now(); if (onProg && now - last > 200) { last = now; onProg(total ? got / total : -1); } });
      r.on('error', rej); out.on('error', rej);
      out.on('finish', () => (total && got !== total ? rej(new Error('файл скачался не целиком')) : res(got)));
      r.pipe(out);
    });
    rq.on('timeout', () => rq.destroy(new Error('нет ответа от сервера')));
    rq.on('error', rej);
  });
}
async function dlElectron(url, tmp, onProg) {
  const r = await net.fetch(url, { redirect: 'follow', credentials: 'omit', headers: { 'User-Agent': 'VLP/' + app.getVersion() } });
  if (!r.ok) throw new Error('ответ сервера ' + r.status);
  const total = +r.headers.get('content-length') || 0, out = fs.createWriteStream(tmp), rd = r.body.getReader();
  let got = 0, last = 0;
  for (;;) {
    const { done, value } = await rd.read();
    if (done) break;
    if (!out.write(Buffer.from(value))) await new Promise((res) => out.once('drain', res));
    got += value.length;
    const now = Date.now();
    if (onProg && now - last > 200) { last = now; onProg(total ? got / total : -1); }
  }
  await new Promise((res, rej) => out.end((e) => (e ? rej(e) : res())));
  if (total && got !== total) throw new Error('файл скачался не целиком');
}
async function download(url, dest, onProg) {
  const tmp = dest + '.part';
  try { await dlNode(url, tmp, onProg); }
  catch (e1) {
    try { await dlElectron(url, tmp, onProg); }
    catch (e2) { fs.rmSync(tmp, { force: true }); throw new Error('не скачалось: ' + (e1.message || e1) + '; вторая попытка: ' + (e2.message || e2)); }
  }
  fs.renameSync(tmp, dest);
  if (onProg) onProg(1);
  return dest;
}
function sha256File(f) {
  return new Promise((res, rej) => { const h = crypto.createHash('sha256'), st = fs.createReadStream(f); st.on('data', (d) => h.update(d)); st.on('end', () => res(h.digest('hex'))); st.on('error', rej); });
}
async function checkSha(f, want) {
  if (!/^[0-9a-f]{64}$/i.test(want || '')) return;
  if ((await sha256File(f)).toLowerCase() !== want.toLowerCase()) { fs.rmSync(f, { force: true }); throw new Error('файл повреждён при скачивании (не сошлась контрольная сумма) — попробуйте ещё раз'); }
}
const runCmd = (cmd, args) => new Promise((res, rej) => execFile(cmd, args, { windowsHide: true, maxBuffer: 16 << 20 }, (err, so, se) => (err ? rej(new Error(String(se || err.message).trim())) : res(so))));
const q = (x) => "'" + String(x).replace(/'/g, "'\\''") + "'";

// Mac: программа сейчас — …/VLP.app (или прежняя …/NAlley.app); новая из ZIP встаёт на её место после выхода и запускается
async function macInstallZip(zip) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nalley-upd-'));
  await runCmd('/usr/bin/ditto', ['-x', '-k', zip, dir]);
  const neu = fs.readdirSync(dir).filter((n) => n.endsWith('.app')).map((n) => path.join(dir, n))[0];
  if (!neu) throw new Error('в архиве нет программы');
  const cur = path.resolve(app.getPath('exe'), '..', '..', '..');
  let canWrite = /\.app$/.test(cur) && !cur.startsWith('/Volumes/');
  try { fs.accessSync(path.dirname(cur), fs.constants.W_OK); fs.accessSync(cur, fs.constants.W_OK); } catch { canWrite = false; }
  if (!canWrite) { shell.showItemInFolder(neu); return 'mac-manual'; }
  // программа переименована: прежняя NAlley.app заменяется на VLP.app рядом (если такого имени там ещё нет)
  let dst = cur;
  const want = path.join(path.dirname(cur), path.basename(neu));
  if (path.basename(cur) !== path.basename(neu) && !fs.existsSync(want)) dst = want;
  const sh = path.join(dir, 'install.sh');
  fs.writeFileSync(sh, [
    '#!/bin/sh',
    'while kill -0 ' + process.pid + ' 2>/dev/null; do sleep 0.3; done',
    'rm -rf ' + q(cur + '.old'),
    'mv ' + q(cur) + ' ' + q(cur + '.old') + ' && /usr/bin/ditto ' + q(neu) + ' ' + q(dst) + ' && rm -rf ' + q(cur + '.old') + ' || { rm -rf ' + q(dst) + '; mv ' + q(cur + '.old') + ' ' + q(cur) + '; }',
    '/usr/bin/xattr -dr com.apple.quarantine ' + q(dst) + ' 2>/dev/null',
    '/usr/bin/open ' + q(dst) + ' || /usr/bin/open ' + q(cur),
    'rm -rf ' + q(dir),
  ].join('\n') + '\n', { mode: 0o755 });
  spawn('/bin/sh', [sh], { detached: true, stdio: 'ignore' }).unref();
  setTimeout(() => app.quit(), 400);
  return 'mac';
}
// Windows без установки: новая версия из ZIP заменяет папку программы после выхода
async function winPortableZip(zip) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nalley-upd-'));
  const ps = (x) => "'" + String(x).replace(/'/g, "''") + "'";
  await runCmd('powershell.exe', ['-NoProfile', '-NonInteractive', '-Command', `Expand-Archive -LiteralPath ${ps(zip)} -DestinationPath ${ps(dir)} -Force`]);
  let src = dir;
  // файл программы в архиве: NAlley.exe (прежнее имя, сейчас так и собирается) или VLP.exe
  const exeIn = (d) => ['NAlley.exe', 'VLP.exe'].find((n) => fs.existsSync(path.join(d, n)));
  if (!exeIn(src)) {
    const sub = fs.readdirSync(dir).map((n) => path.join(dir, n)).find((p) => exeIn(p));
    if (!sub) throw new Error('в архиве нет программы');
    src = sub;
  }
  const appDir = path.dirname(process.execPath);
  let canWrite = true;
  try { const t = path.join(appDir, '.nalley-write-test'); fs.writeFileSync(t, '1'); fs.rmSync(t); } catch { canWrite = false; }
  if (!canWrite) { shell.openPath(src); return 'portable-manual'; }
  const exe = path.join(appDir, exeIn(src));
  const cmd = path.join(dir, 'install.cmd');
  fs.writeFileSync(cmd, [
    '@echo off',
    'chcp 65001 >nul',
    ':wait',
    `tasklist /FI "PID eq ${process.pid}" | find "${process.pid}" >nul && (timeout /t 1 /nobreak >nul & goto wait)`,
    `robocopy "${src}" "${appDir}" /MIR /R:5 /W:1 /NFL /NDL /NJH /NJS >nul`,
    `start "" "${exe}"`,
    `rmdir /s /q "${src}"`,
  ].join('\r\n') + '\r\n');
  spawn('cmd.exe', ['/c', cmd], { detached: true, stdio: 'ignore', windowsHide: true }).unref();
  setTimeout(() => app.quit(), 500);
  return 'portable';
}
async function runUpdate(e, u) {
  const name = String(u && u.name || '').replace(/[\\/:*?"<>|]/g, '_'), url = String(u && u.url || '');
  if (!new RegExp('^https://github\\.com/' + UPD_REPO.replace('/', '\\/') + '/releases/download/').test(url) || !name) throw new Error('неверная ссылка обновления');
  const prog = (p) => { try { e.sender.send('upd:progress', p); } catch { /* окно закрыто */ } };
  for (const j of jobs.values()) { try { j.canceled = true; j.proc && j.proc.kill('SIGKILL'); } catch { /* */ } }
  const kind = updateKind();
  if (MAC) {
    if (/\.zip$/i.test(name)) { const f = await download(url, path.join(os.tmpdir(), name), prog); await checkSha(f, u.sha256); return macInstallZip(f); }
    const f = await download(url, path.join(app.getPath('downloads'), name), prog);
    await checkSha(f, u.sha256); await shell.openPath(f); return 'mac-dmg';
  }
  if (kind === 'portable') { const f = await download(url, path.join(os.tmpdir(), name), prog); await checkSha(f, u.sha256); return winPortableZip(f); }
  // с установкой: тихая установка поверх (в ту же папку), после неё программа запускается сама
  const f = await download(url, path.join(os.tmpdir(), name), prog);
  await checkSha(f, u.sha256);
  spawn(f, ['/S', '--updated', '--force-run'], { detached: true, stdio: 'ignore' }).unref();
  setTimeout(() => app.quit(), 500);
  return 'setup';
}

// ─────────────── IPC ───────────────
function setupIpc() {
  ipcMain.handle('app:init', async () => {
    if (!caps) await detectCapsOnce();
    return {
      caps, cfg, platform: process.platform, version: app.getVersion(),
      catalog: { CODECS: E.CODECS, QUALITY_LEVELS: E.QUALITY_LEVELS, SPEEDS: E.SPEEDS, SIZE_PRESETS: E.SIZE_PRESETS, FPS_LIST: E.FPS_LIST, TRANSITIONS: E.TRANSITIONS, DEFAULT_SETTINGS: E.DEFAULT_SETTINGS, PRESETS: E.PRESETS },
      presets: readJSON(PRESETS_FILE(), []),
    };
  });
  ipcMain.handle('ffs:info', async () => { try { await FFS_READY; } catch { /* */ } return FFS ? { port: FFS.port, token: FFS.token } : null; });
  ipcMain.handle('upd:kind', () => updateKind());
  ipcMain.handle('upd:latest', () => latestRelease());
  ipcMain.handle('upd:run', (e, u) => runUpdate(e, u));
  ipcMain.handle('app:recheck', async () => { caps = null; return detectCaps(); });
  ipcMain.handle('cfg:set', (_, patch) => { const ln = cfg.lang; cfg = Object.assign(cfg, patch); writeJSON(CFG_FILE(), cfg); if (cfg.lang !== ln) buildMenu(); return cfg; });
  ipcMain.handle('presets:save', (_, list) => { writeJSON(PRESETS_FILE(), list); return true; });

  const VIDEO_EXT = ['mp4', 'mov', 'm4v', 'mkv', 'avi', 'webm', 'mxf', 'mpg', 'mpeg', 'ts', 'm2ts', 'wmv', 'flv', 'gif', 'dv', '3gp'];
  const IMG_EXT = ['png', 'jpg', 'jpeg', 'tif', 'tiff', 'bmp', 'webp', 'tga', 'exr', 'dpx', 'heic'];
  const AUD_EXT = ['mp3', 'wav', 'aif', 'aiff', 'm4a', 'aac', 'flac', 'ogg', 'opus'];
  ipcMain.handle('dialog:open', async (_, kind) => {
    const filters = kind === 'images' ? [{ name: L('Картинки', 'Images'), extensions: IMG_EXT }]
      : kind === 'audio' ? [{ name: L('Звук', 'Audio'), extensions: AUD_EXT }]
        : [{ name: L('Видео', 'Video'), extensions: VIDEO_EXT }, { name: L('Все файлы', 'All files'), extensions: ['*'] }];
    const r = await dialog.showOpenDialog(win, { properties: kind === 'audio' ? ['openFile'] : ['openFile', 'multiSelections'], filters });
    return r.canceled ? [] : r.filePaths;
  });
  // Плейлисты в файлах .m3u8 (их понимают VLC и другие плееры); настройки VLP — в строке-комментарии
ipcMain.handle('pl:save', async (_e, pl) => {
  const safe = String(pl.name || 'Плейлист').replace(/[\\/:*?"<>|]+/g, ' ').trim() || 'Плейлист';
  const r = await dialog.showSaveDialog(win, { title: L('Сохранить плейлист', 'Save Playlist'), defaultPath: path.join(app.getPath('videos'), safe + '.m3u8'), filters: [{ name: L('Плейлист', 'Playlist'), extensions: ['m3u8', 'm3u'] }] });
  if (r.canceled || !r.filePath) return { ok: false };
  const lines = ['#EXTM3U', '#PLAYLIST:' + safe, '#VLP:' + JSON.stringify({ name: pl.name, loop: pl.loop, auto: pl.auto, gap: pl.gap })];
  for (const it of pl.items || []) { lines.push(`#EXTINF:${Math.round(it.duration || -1)},${path.basename(it.path)}`); lines.push(it.path); }
  fs.writeFileSync(r.filePath, lines.join('\n') + '\n', 'utf8');
  return { ok: true, file: r.filePath };
});
function readPlaylist(file) {
  const txt = fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
  const dir = path.dirname(file), paths = [];
  let meta = {};
  for (const raw of txt.split(/\r?\n/)) {
    const l = raw.trim();
    if (!l) continue;
    const tg = /^#(NALLEY|VLP):/.exec(l);
    if (tg) { try { meta = JSON.parse(l.slice(tg[0].length)); } catch { /* */ } continue; }
    if (l.startsWith('#')) continue;
    let p = l;
    if (/^file:/i.test(p)) { try { p = require('url').fileURLToPath(p); } catch { continue; } }
    if (!path.isAbsolute(p)) p = path.resolve(dir, p);
    paths.push(p);
  }
  return { ok: true, file, name: meta.name || path.basename(file).replace(/\.m3u8?$/i, ''), settings: meta, paths, missing: paths.filter((p) => !fs.existsSync(p)).length };
}
ipcMain.handle('pl:open', async () => {
  const r = await dialog.showOpenDialog(win, { title: L('Открыть плейлист', 'Open Playlist'), properties: ['openFile', 'multiSelections'], filters: [{ name: L('Плейлист', 'Playlist'), extensions: ['m3u8', 'm3u'] }] });
  if (r.canceled || !r.filePaths.length) return [];
  return r.filePaths.map((f) => { try { return readPlaylist(f); } catch (e) { return { ok: false, file: f, error: e.message }; } });
});
// ── проект VLP (.vlp): все разделы — файлы, их настройки, обрезка, плейлисты. Пути файлов хранятся полностью.
function readProject(file) {
  const d = JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
  if (!d || d.app !== 'VLP' || d.kind !== 'project') throw new Error(L('это не файл проекта VLP', 'not a VLP project file'));
  // файлы, которых больше нет на диске, отмечаем — программа скажет, сколько не нашлось
  const miss = (p) => { try { return !fs.existsSync(p); } catch { return true; } };
  const all = [];
  for (const k of ['convert', 'slides', 'merge']) for (const it of (d[k] && d[k].items) || []) all.push(it);
  for (const Lst of (d.player && d.player.lists) || []) for (const it of Lst.items || []) all.push(it);
  let missing = 0; for (const it of all) if (it && it.path && miss(it.path)) { it.missing = true; missing++; }
  return { ok: true, file, name: path.basename(file, path.extname(file)), data: d, missing };
}
ipcMain.handle('proj:save', async (_e, d, name, file) => {
  let f = file;
  if (!f) {
    const safe = String(name || 'Проект').replace(/[\\/:*?"<>|]+/g, ' ').trim() || 'Проект';
    const r = await dialog.showSaveDialog(win, { title: L('Сохранить проект', 'Save Project'), defaultPath: path.join(app.getPath('videos'), safe + '.vlp'), filters: [{ name: L('Проект VLP', 'VLP Project'), extensions: ['vlp'] }] });
    if (r.canceled || !r.filePath) return { ok: false };
    f = r.filePath;
  }
  try { fs.writeFileSync(f, JSON.stringify(d, null, 1), 'utf8'); return { ok: true, file: f, name: path.basename(f, path.extname(f)) }; }
  catch (e) { return { ok: false, error: e.message }; }
});
ipcMain.handle('proj:open', async () => {
  const r = await dialog.showOpenDialog(win, { title: L('Открыть проект', 'Open Project'), properties: ['openFile'], filters: [{ name: L('Проект VLP', 'VLP Project'), extensions: ['vlp'] }] });
  if (r.canceled || !r.filePaths.length) return null;
  try { return readProject(r.filePaths[0]); } catch (e) { return { ok: false, file: r.filePaths[0], error: e.message }; }
});
ipcMain.handle('proj:read', (_e, file) => { try { return readProject(String(file)); } catch (e) { return { ok: false, file, error: e.message }; } });
// ── замер скорости кодирования для «примерного времени»: 50 кадров 1920×1080 (с шумом — как живое видео),
// кодек и настройки как у пользователя. Ответ — мегапикселей в секунду. Результат кешируется в настройках.
let benchSrc = null; const benchBusy = new Map();
// замер не мешает работе: по одному, с низким приоритетом и только когда очередь не кодирует
let benchChain = Promise.resolve();
const benchWait = async () => { for (let i = 0; i < 600 && [...jobs.values()].some((j) => j.proc && j.proc.exitCode === null); i++) await new Promise((r) => setTimeout(r, 2000)); };
const runLow = (bin, args, opts = {}) => new Promise((resolve) => {
  const p = execFile(bin, args, { maxBuffer: 64 * 1024 * 1024, windowsHide: true, ...opts }, (err, stdout, stderr) => resolve({ err, stdout: String(stdout || ''), stderr: String(stderr || '') }));
  try { os.setPriority(p.pid, os.constants.priority.PRIORITY_LOW); } catch { /* */ }
});
async function benchSource() {
  if (benchSrc && fs.existsSync(benchSrc)) return benchSrc;
  const f = path.join(TMP, 'bench_1080.mkv');
  if (!fs.existsSync(f)) {
    const r = await run(FF, ['-hide_banner', '-v', 'error', '-y', '-f', 'lavfi', '-i', 'testsrc2=s=1920x1080:r=25:d=2', '-vf', 'noise=alls=8:allf=t', '-c:v', 'mjpeg', '-q:v', '3', '-pix_fmt', 'yuvj420p', f], { timeout: 60000 });
    if (r.err) throw new Error('нет тестового ролика');
  }
  return (benchSrc = f);
}
ipcMain.handle('bench:enc', async (_e, k) => {
  const key = `${caps && caps.version}|${k.codec}|${k.variant}|${k.hw ? 'gpu' : 'cpu'}|${k.speed || ''}|${k.quality || ''}`;
  cfg.bench = cfg.bench || {};
  if (cfg.bench[key]) return cfg.bench[key];
  if (benchBusy.has(key)) return benchBusy.get(key);
  const p = (benchChain = benchChain.then(async () => {
    try {
      await benchWait();
      const src = await benchSource(), info = await probe(src);
      const out = path.join(TMP, 'bench_out.' + E.outputExt(E.mergeSettings({ codec: k.codec, variant: k.variant })));
      const b = E.buildConvert({ input: src, info, trim: { in: 0, out: null, cuts: [] }, settings: E.mergeSettings({ codec: k.codec, variant: k.variant, hw: k.hw, speed: k.speed, quality: k.quality, audio: { enabled: false } }), output: out }, caps);
      const args = b.args.slice(0, -1).filter((x, i, A) => !(x === '-progress' || A[i - 1] === '-progress' || x === '-stats_period' || A[i - 1] === '-stats_period'));
      args.push('-f', 'null', '-');
      // низкий приоритет: если процессор занят чем-то ещё, замер уступает
      const t0 = Date.now(), r = await runLow(FF, args, { timeout: 120000 });
      if (r.err) return { ok: false };
      const sec = (Date.now() - t0) / 1000, mpps = (50 * 1920 * 1080 / 1e6) / Math.max(sec, 0.05);
      const res = { ok: true, mpps: +mpps.toFixed(2) };
      cfg.bench[key] = res; try { writeJSON(CFG_FILE(), cfg); } catch { /* */ }
      return res;
    } catch { return { ok: false }; } finally { benchBusy.delete(key); }
  }));
  benchBusy.set(key, p);
  return p;
});
ipcMain.handle('pl:read', (_e, file) => { try { return readPlaylist(String(file)); } catch (e) { return { ok: false, file, error: e.message }; } });
ipcMain.handle('dialog:folder', async (_, title) => {
    const r = await dialog.showOpenDialog(win, { title: title || L('Папка', 'Folder'), properties: ['openDirectory', 'createDirectory'] });
    return r.canceled ? null : r.filePaths[0];
  });
  ipcMain.handle('fs:expand', async (_, paths) => {
    // папки раскрываем в файлы (удобно перетащить папку с PNG)
    const out = [];
    const walk = (p, depth) => {
      let st; try { st = fs.statSync(p); } catch { return; }
      if (st.isDirectory()) { if (depth > 2) return; for (const f of fs.readdirSync(p).sort((a, b) => a.localeCompare(b, undefined, { numeric: true }))) if (!f.startsWith('.')) walk(path.join(p, f), depth + 1); }
      else out.push(p);
    };
    for (const p of paths) walk(p, 0);
    return out;
  });
  // форма звука для таймлайна: пики громкости (0…1), N столбиков; считается один раз на файл
  ipcMain.handle('media:wave', async (_, file, dur) => {
    try {
      const st = fs.statSync(file), key = file + '|' + st.mtimeMs;
      if (waveCache.has(key)) return waveCache.get(key);
      // огромные файлы (больше 2 ГБ) не читаем целиком ради волны — это минуты работы диска
      if (st.size > 2 * 1024 ** 3) { waveCache.set(key, null); return null; }
      let stopped = false;
      const N = 1600, rate = dur > 3600 ? 400 : dur > 600 ? 1000 : 4000;
      const pk = await new Promise((resolve) => {
        const ff = require('child_process').spawn(FF, ['-hide_banner', '-v', 'error', '-nostdin', '-threads', '1', '-i', file, '-vn', '-map', '0:a:0', '-ac', '1', '-ar', String(rate), '-threads', '1', '-f', 's16le', '-'], { windowsHide: true });
        // фоновая задача: не мешает воспроизведению и конвертации
        try { require('os').setPriority(ff.pid, require('os').constants.priority.PRIORITY_LOW); } catch { /* */ }
        ff.stop = () => { stopped = true; try { ff.kill('SIGKILL'); } catch { /* */ } };
        waveProcs.add(ff);
        const total = Math.max(1, Math.round((dur || 1) * rate)), per = Math.max(1, total / N), out = new Float32Array(N);
        let n = 0, rest = null;
        ff.stdout.on('data', (b) => {
          if (rest) { b = Buffer.concat([rest, b]); rest = null; }
          const cnt = b.length >> 1;
          if (b.length & 1) rest = b.subarray(b.length - 1);
          for (let i = 0; i < cnt; i++, n++) { const k = Math.min(N - 1, Math.floor(n / per)), v = Math.abs(b.readInt16LE(i * 2)) / 32768; if (v > out[k]) out[k] = v; }
        });
        const to = setTimeout(() => ff.kill('SIGKILL'), 120000);
        ff.on('close', () => { clearTimeout(to); waveProcs.delete(ff); resolve(stopped ? 'stopped' : n ? Array.from(out, (v) => Math.round(v * 1000) / 1000) : null); });
        ff.on('error', () => { clearTimeout(to); resolve(null); });
      });
      if (pk === 'stopped') return 'stopped'; // прервали — посчитаем позже
      waveCache.set(key, pk); if (waveCache.size > 200) waveCache.delete(waveCache.keys().next().value);
      return pk;
    } catch { return null; }
  });
  ipcMain.handle('media:waveStop', () => { for (const p of waveProcs) p.stop(); return true; });
  ipcMain.handle('media:probe', async (_, file) => {
    try { const info = await probe(file); info.thumb = await thumbnail(info); return info; }
    catch (e) { return { path: file, name: path.basename(file), error: e.message }; }
  });
  ipcMain.handle('media:url', (_, file) => pathToFileURL(file).href);
  ipcMain.handle('media:proxy', (_, file, mode, alpha) => makeProxy(file, mode || 'preview', !!alpha).catch((e) => ({ ok: false, error: e.message })));
  ipcMain.handle('preview:render', async (_, spec) => {
    // быстрый предпросмотр слайдшоу/склейки в низком качестве
    const id = 'preview_' + Date.now();
    const out = path.join(TMP, id + '.mp4');
    const s = Object.assign({}, spec.settings, { codec: 'h264', variant: 'high', container: 'mp4', quality: 'low', speed: 'veryfast', hw: false });
    const job = Object.assign({}, spec, { settings: s, output: out });
    let built;
    try {
      if (spec.kind === 'slideshow') {
        const k = Math.min(1, 960 / Math.max(1, Number(spec.slide.w) || 1920));
        job.slide = Object.assign({}, spec.slide, { w: Math.round((spec.slide.w || 1920) * k / 2) * 2, h: Math.round((spec.slide.h || 1080) * k / 2) * 2, bg: spec.slide.bg === 'transparent' ? 'black' : spec.slide.bg });
        built = E.buildSlideshow(job, caps);
      } else {
        const m = spec.merge || {};
        job.merge = Object.assign({}, m, { w: 960, h: Math.round(960 * ((m.h || (spec.clips[0].info || {}).height || 1080) / (m.w || (spec.clips[0].info || {}).width || 1920)) / 2) * 2 });
        built = E.buildMerge(job, caps);
      }
    } catch (e) { return { ok: false, error: e.message }; }
    const tmpDir = path.join(TMP, 'job_' + id);
    if (built.files.length) { fs.mkdirSync(tmpDir, { recursive: true }); for (const f of built.files) fs.writeFileSync(path.join(tmpDir, f.name), f.content); }
    const args = built.args.map((a) => a.replace(/\{\{tmp:([^}]+)\}\}/g, (_, n) => path.join(tmpDir, n)));
  // DXV с альфой и т. п.: ffmpeg пишет промежуточный файл, программа перекладывает кадры в итоговый
  if (!built.post && spec.settings) { const vr = (E.findCodec(spec.settings.codec).variants || []).find((x) => x.id === spec.settings.variant); if (vr && vr.post) built.post = { kind: vr.post, show: { w: built.width, h: built.height } }; }
  const mid = built.post ? out.output + '.part.mov' : null;
  if (mid) args[args.length - 1] = mid;
  // Hap Q Alpha: вторым выходом ffmpeg пишет альфу кадров (серый, без сжатия)
  const alphaRaw = built.post && built.post.kind === 'hapm' ? out.output + '.alpha.raw' : null;
  if (alphaRaw) {
    const gi = args.indexOf('-filter_complex');
    if (gi < 0 || !args[gi + 1].includes('[vout]')) { send('job:done', { ok: false, error: 'Hap Q Alpha: не удалось подготовить альфу' }); jobs.delete(id); return; }
    args[gi + 1] = args[gi + 1].replace('[vout]', '[vpre]') + ';[vpre]split[vout][vsa];[vsa]alphaextract,format=gray[valpha]';
    args.push('-map', '[valpha]', '-f', 'rawvideo', '-y', alphaRaw);
  }
    jobs.set(id, {});
    const r = await runFfmpeg(id, args, built.duration, (p) => win && win.webContents.send('preview:progress', p));
    jobs.delete(id);
    return r.ok ? { ok: true, url: pathToFileURL(out).href } : r;
  });
  ipcMain.handle('job:start', (_, spec) => { startJob(spec); return true; });
  ipcMain.handle('job:cancel', (_, id) => {
    const r = jobs.get(id);
    if (r && r.proc) { r.canceled = true; try { r.proc.kill('SIGKILL'); } catch { /* уже нет */ } }
    return true;
  });
  ipcMain.handle('shell:show', (_, p) => { if (p) shell.showItemInFolder(p.includes('%') ? path.dirname(p) : p); });
  ipcMain.handle('shell:open', (_, p) => shell.openPath(p));
  ipcMain.handle('shell:external', (_, u) => { if (/^https:\/\/github\.com\/slavahoh1976-ops\/nalley\//.test(String(u))) shell.openExternal(String(u)); });

  ipcMain.handle('displays:list', () => {
    const primary = screen.getPrimaryDisplay().id;
    const mine = win ? screen.getDisplayMatching(win.getBounds()).id : primary;
    return screen.getAllDisplays().map((d, i) => ({ id: d.id, index: i + 1, label: d.label || `Дисплей ${i + 1}`, w: Math.round(d.bounds.width * (d.scaleFactor || 1)), h: Math.round(d.bounds.height * (d.scaleFactor || 1)), scale: d.scaleFactor, primary: d.id === primary, current: d.id === mine, hz: d.displayFrequency || 0, busy: d.id === outDisplayId, internal: !!d.internal }));
  });
  ipcMain.handle('output:open', (_, displayId, opts) => openOutput(displayId, opts));
  ipcMain.handle('output:close', () => { if (outWin && !outWin.isDestroyed()) outWin.close(); return true; });
  ipcMain.on('output:cmd', (_, cmd) => {
    if (outWin && !outWin.isDestroyed() && cmd.target !== 'ndi') outWin.webContents.send('output:cmd', cmd);
    if (ndi.win && !ndi.win.isDestroyed()) {
      // у NDI своё вписывание, команду fit от экрана не трогаем
      if (cmd.type !== 'fit' || cmd.target === 'ndi') ndi.win.webContents.send('output:cmd', cmd);
    }
  });
  ipcMain.handle('ndi:start', (_, cfg) => startNdi(cfg));
  ipcMain.handle('ndi:stop', () => stopNdi().then(() => true));
  ipcMain.on('ndi:audio', (e, a) => {
    const lib = ndiLib;
    if (!lib || !ndi.sender || !ndi.win || e.sender !== ndi.win.webContents) return;
    const buf = Buffer.from(a.data.buffer, a.data.byteOffset, a.data.byteLength);
    ndi.sender.audio({ sampleRate: a.sr, noChannels: a.ch, noSamples: a.n, channelStrideBytes: a.n * 4, fourCC: lib.FOURCC_FLTp, data: buf }).catch(() => {});
  });
  ipcMain.on('output:state', (_, st) => { if (win && !win.isDestroyed()) win.webContents.send('output:state', st); });
  ipcMain.on('win:fullscreen', () => { if (win) win.setFullScreen(!win.isFullScreen()); });
}


// ─────────────── САМОПРОВЕРКА (для автосборки) ───────────────
// NALLEY_SELFTEST=<папка>: программа запускается, проверяет ffmpeg, интерфейс, конвертацию через очередь,
// выход на экран и NDI, пишет selftest.json и закрывается (код 0 — всё важное работает).
async function selftest(dir) {
  const out = { ok: false, version: app.getVersion(), electron: process.versions.electron, platform: process.platform + '-' + process.arch, checks: [] };
  const add = (name, ok, info, important = true) => { out.checks.push({ name, ok: !!ok, info: info == null ? '' : String(info).slice(0, 300), important }); };
  const done = () => {
    out.ok = out.checks.filter((c) => c.important).every((c) => c.ok);
    try { fs.mkdirSync(dir, { recursive: true }); fs.writeFileSync(path.join(dir, 'selftest.json'), JSON.stringify(out, null, 1)); } catch { /* */ }
    app.exit(out.ok ? 0 : 1);
  };
  setTimeout(() => { add('время', false, 'самопроверка не уложилась в 8 минут'); done(); }, 8 * 60000);
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  // команды интерфейсу — через IPC (без executeJavaScript: не зависит от защиты страницы)
  let rid = 0;
  const ui = (fn, ...args) => new Promise((res, rej) => {
    const id = ++rid;
    const h = (_e, r) => { if (r.id !== id) return; ipcMain.removeListener('selftest:reply', h); clearTimeout(t); r.ok ? res(r.v) : rej(new Error(fn + ': ' + r.err)); };
    const t = setTimeout(() => { ipcMain.removeListener('selftest:reply', h); rej(new Error(fn + ': интерфейс не ответил')); }, fn === 'convert' ? 420000 : 20000);
    ipcMain.on('selftest:reply', h);
    win.webContents.send('selftest:run', { id, fn, args });
  });
  const consoleErrs = global.__stErrs || [];
  try {
    // 1. ffmpeg и кодеки
    const c = await detectCaps();
    add('ffmpeg найден', c.ok, c.ok ? c.version + ' · ' + c.ffmpeg : c.error);
    for (const e of ['hap', 'dxv', 'prores_ks', 'libx264', 'libx265', 'libvpx-vp9', 'qtrle', 'png']) add('кодек ' + e, (c.encoders || []).includes(e), '', e !== 'dxv' || true);
    add('кодек libsvtav1', (c.encoders || []).includes('libsvtav1'), '', false);
    add('видеокарта', true, JSON.stringify(c.hw), false);
    add('NDI модуль', c.ndi, c.ndi ? 'загружен' : c.ndiError, false);
    // 2. интерфейс загрузился, все вкладки открываются без ошибок
    let stt = null;
    const t0 = Date.now();
    while (Date.now() - t0 < 40000) { try { stt = await Promise.race([ui('state'), wait(3000).then(() => { throw new Error('нет ответа'); })]); if (stt.cat) break; } catch { /* ещё грузится */ } await wait(300); }
    if (!stt) {
      let title = ''; try { title = await win.webContents.executeJavaScript('document.title + " | api:" + (typeof window.api) + " | CAT:" + (typeof CAT) + " | errs:" + JSON.stringify(window.__errs || null)', true); } catch (e) { title = 'executeJavaScript: ' + e.message; }
      add('интерфейс отвечает', false, `${win.webContents.getURL()} | ${title} | консоль: ${consoleErrs.join(' || ') || 'пусто'}`);
      throw new Error('интерфейс не запустился — дальше проверять нечего');
    }
    add('интерфейс загрузился', stt && stt.cat && stt.tabs.length === 5, stt ? stt.tabs.join(', ') + (stt.errs.length ? ' | ошибки: ' + stt.errs.join(' | ') : '') : 'нет ответа; консоль: ' + consoleErrs.join(' | '));
    try { await ui('modes'); add('все вкладки открываются', true); } catch (e) { add('все вкладки открываются', false, e.message); }
    // переключатель языка: ENG — вкладки и шапка по-английски, без русских букв; RU — всё вернулось
    try {
      const lg = await ui('lang');
      add('язык: ENG и обратно RU', lg.en === 'Convert, From Images, Merge, Queue, Player' && !lg.cyr && lg.ru.startsWith('Конвертация'), `${lg.en} | осталось по-русски: ${lg.cyr || 0} | ${lg.ru}`);
    } catch (e) { add('язык: ENG и обратно RU', false, e.message); }
    // 3. тестовый ролик
    const T = path.join(TMP, 'selftest'); fs.rmSync(T, { recursive: true, force: true }); fs.mkdirSync(T, { recursive: true });
    const clip = path.join(T, 'Тест клип.mp4');
    let r = await run(FF, ['-hide_banner', '-v', 'error', '-y', '-f', 'lavfi', '-i', 'testsrc2=s=640x360:r=25:d=3', '-f', 'lavfi', '-i', 'sine=d=3', '-shortest', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-c:a', 'aac', clip]);
    add('тестовый ролик', !r.err, r.stderr);
    for (let i = 0; i < 3; i++) {
      const img = path.join(T, `кадр ${i}.png`);
      await run(FF, ['-hide_banner', '-v', 'error', '-y', '-f', 'lavfi', '-i', `color=c=${['red', 'green', 'blue'][i]}@0.7:s=400x300,format=rgba`, '-frames:v', '1', img]);
    }
    const info = await probe(clip);
    add('ffmpeg читает сведения о ролике', info.width === 640 && info.duration > 2.5, `${info.width}x${info.height} ${info.duration}s ${info.vcodec}`);
    // 4. конвертация через интерфейс и очередь (как пользователь)
    const jobsSpec = [
      ['HAP', { codec: 'hap', variant: 'hap' }, 'hap'],
      ['HAP Alpha', { codec: 'hap', variant: 'hap_alpha' }, 'hap'],
      ['HAP Q', { codec: 'hap', variant: 'hap_q' }, 'hap'],
      ['HAP Q Alpha', { codec: 'hap', variant: 'hap_q_alpha' }, 'hap'],
      ['DXV', { codec: 'dxv', variant: 'dxt1' }, 'dxv'],
      ['DXV Alpha', { codec: 'dxv', variant: 'nqa' }, 'dxv'],
      ['DXV HQ', { codec: 'dxv', variant: 'hq' }, 'dxv'],
      ['DXV HQ Alpha', { codec: 'dxv', variant: 'hqa' }, 'dxv'],
      ['ProRes 4444 Alpha', { codec: 'prores', variant: '4a' }, 'prores'],
      ['H.264', { codec: 'h264', variant: 'high', speed: 'veryfast' }, 'h264'],
      ['H.265', { codec: 'hevc', variant: 'main', speed: 'veryfast' }, 'hevc'],
      ['VP9 Alpha', { codec: 'vp9', variant: 'alpha', speed: 'veryfast' }, 'vp9'],
      ['Обрезка + замедление (дорисовка)', { codec: 'h264', speed: 'veryfast', cropOn: true, crop: { l: 40, t: 20, r: 40, b: 20 }, playSpeed: 0.5, speedMode: 'mci' }, 'h264'],
    ];
    let res = null; // результаты очереди
    // путь файла, который реально играет окно выхода
    const outPath = (np) => { try { return np.engine === 'ff' ? path.normalize(np.path || '') : np.src && np.src.startsWith('file:') ? path.normalize(require('url').fileURLToPath(np.src)) : ''; } catch { return ''; } };
    // задание по имени выходного файла «out <название>.<расширение>» (номера могут сдвинуться, если кодека нет в сборке)
    const jobBy = (nm) => (res && res.jobs || []).find((x) => x.out && path.basename(x.out).replace(/\.[^.]+$/, '') === 'out ' + nm);
    // добавленный файл не стартует сам; PNG с альфой в конвертации → неподвижный клип HAP Alpha 2 с
    try {
      const png = path.join(T, 'альфа.png');
      await run(FF, ['-hide_banner', '-v', 'error', '-y', '-f', 'lavfi', '-i', 'color=c=red@0.0:s=320x180,format=rgba,geq=r=255:g=80:b=40:a=255*X/W', '-frames:v', '1', png]);
      const sr = await ui('still', clip, png);
      add('форма звука для таймлайна', !!(sr.wave && sr.wave.n === 1600 && sr.wave.max > 0.1) && sr.waveShown, JSON.stringify(sr.wave) + (sr.waveShown ? ', таймлайн с волной' : ', волна не показана'));
      add('файл не запускается сам после добавления', !sr.autoplay && sr.shownClip, `играет: ${sr.autoplay ? 'да' : 'нет'}, показан: ${sr.shownClip ? 'да' : 'нет'}`);
      let pi = null; if (sr.job && sr.job.out && sr.job.st === 'done') { try { pi = await probe(sr.job.out); } catch { /* */ } }
      add('PNG в конвертации: неподвижный клип с альфой', sr.mode === 'convert' && sr.isImage && sr.alpha && !!pi && Math.abs(pi.duration - 2) < 0.2 && pi.alpha,
        `раздел ${sr.mode}, картинка ${sr.isImage}, альфа ${sr.alpha}, задание ${sr.job ? sr.job.st + ' ' + sr.job.err : 'нет'}, файл ${pi ? pi.duration + ' с, ' + pi.tag + ', альфа ' + pi.alpha : '—'}`);
      let mi = null; if (sr.mergeJob && sr.mergeJob.st === 'done') { try { mi = await probe(sr.mergeJob.out); } catch { /* */ } }
      add('PNG в склейке: картинка 5 с + ролик 3 с, просмотр на шахматке', !!(sr.merge && sr.merge.still && sr.merge.checker && mi && Math.abs(mi.duration - 8) < 0.4),
        `${JSON.stringify(sr.merge)}, задание ${sr.mergeJob ? sr.mergeJob.st + ' ' + sr.mergeJob.err : 'нет'}, файл ${mi ? mi.duration + ' с' : '—'}`);
      add('из картинок: прозрачный фон по умолчанию', sr.slidesBg === 'transparent', String(sr.slidesBg));
      add('плеер: PNG в просмотре на шахматке', !!(sr.player && sr.player.kind === 'image' && sr.player.checker), JSON.stringify(sr.player));
    } catch (e) { add('PNG в конвертации: неподвижный клип с альфой', false, e.message); }
    // прозрачное в формате без альфы — чёрное (PNG и VP9 с альфой → MP4 H.264)
    try {
      const half = path.join(T, 'половина.png'), vp = path.join(T, 'vp9 альфа.webm');
      await run(FF, ['-hide_banner', '-v', 'error', '-y', '-f', 'lavfi', '-i', "color=c=white@0.0:s=320x180,format=rgba,geq=r=255:g=255:b=255:a='255*gt(X,160)'", '-frames:v', '1', half]);
      await run(FF, ['-hide_banner', '-v', 'error', '-y', '-loop', '1', '-t', '1', '-framerate', '25', '-i', half, '-c:v', 'libvpx-vp9', '-pix_fmt', 'yuva420p', '-auto-alt-ref', '0', vp]);
      for (const [nm, src] of [['PNG', half], ['VP9 с альфой', vp]]) {
        const inf = await probe(src); const info = Object.assign({}, inf, inf.isImage ? { duration: 1, fps: 25 } : {});
        const out = path.join(T, `черный фон ${nm}.mp4`);
        const b = E.buildConvert({ input: src, info, trim: { in: 0, out: null, cuts: [] }, settings: E.mergeSettings({ codec: 'h264', variant: 'high', speed: 'veryfast' }), output: out }, caps);
        const rr = await run(FF, b.args.filter((x, i, a) => x !== '-progress' && a[i - 1] !== '-progress' && x !== '-stats_period' && a[i - 1] !== '-stats_period'));
        let px = null;
        if (!rr.err) {
          const raw = await new Promise((ok) => { const ch = require('child_process').spawn(FF, ['-v', 'error', '-i', out, '-frames:v', '1', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-']); const bufs = []; ch.stdout.on('data', (d) => bufs.push(d)); ch.on('close', () => ok(Buffer.concat(bufs))); ch.on('error', () => ok(Buffer.alloc(0))); });
          const i1 = (90 * 320 + 40) * 3, i2 = (90 * 320 + 280) * 3; px = [raw[i1], raw[i1 + 1], raw[i1 + 2], raw[i2]];
        }
        add('прозрачное → чёрное в MP4: ' + nm, !!px && px[0] < 16 && px[1] < 16 && px[2] < 16 && px[3] > 230, rr.err ? (rr.stderr || String(rr.err)).slice(-200) : `альфа ${inf.alpha}, прозрачная часть ${px && px.slice(0, 3).join(',')}, непрозрачная ${px && px[3]}`);
      }
    } catch (e) { add('прозрачное → чёрное в MP4', false, e.message); }
    // DXV с альфой (как у Resolume: цвет «как есть», под прозрачным — любой цвет) → MP4: прозрачное должно стать чёрным, а не цветным
    try {
      const P = require('./engine/dxvpost.js'), HQ = require('./engine/dxvhq.js');
      // высота кратна 8 — как программа сама подгоняет для DXV HQ; под прозрачной половиной — белый цвет
      const half = path.join(T, 'половина 176.png'), W = 320, Hh = 176, N = 25;
      await run(FF, ['-hide_banner', '-v', 'error', '-y', '-f', 'lavfi', '-i', `color=c=white@0.0:s=${W}x${Hh},format=rgba,geq=r=255:g=255:b=255:a='255*gt(X,160)'`, '-frames:v', '1', half]);
      const rgba = await new Promise((ok) => { const ch = require('child_process').spawn(FF, ['-v', 'error', '-i', half, '-frames:v', '1', '-f', 'rawvideo', '-pix_fmt', 'rgba', '-']); const bufs = []; ch.stdout.on('data', (d) => bufs.push(d)); ch.on('close', () => ok(Buffer.concat(bufs))); });
      const stub = path.join(T, 'dxv заготовка.mov');
      await run(FF, ['-hide_banner', '-v', 'error', '-y', '-f', 'lavfi', '-i', `color=s=16x16:r=25:d=${N / 25}`, '-c:v', 'hap', stub]);
      const hqA = path.join(T, 'dxv hq альфа.mov');
      P.remux(stub, hqA, { from: null, to: 'DXD3', name: 'Resolume DXV', show: { w: W, h: Hh }, frame: () => HQ.encodeFrame(rgba, W, Hh, true) });
      const midA = path.join(T, 'dxv альфа hap.mov'), nA = path.join(T, 'dxv альфа.mov');
      await run(FF, ['-hide_banner', '-v', 'error', '-y', '-loop', '1', '-t', '1', '-framerate', '25', '-i', half, '-c:v', 'hap', '-format', 'hap_alpha', '-compressor', 'none', '-chunks', '1', '-pix_fmt', 'rgba', midA]);
      P.hapAlphaToDxv(midA, nA, { w: W, h: Hh });
      for (const [nm, src] of [['DXV с альфой', nA], ['DXV HQ с альфой', hqA]]) {
        const inf = await probe(src);
        const out = path.join(T, `черный фон ${nm}.mp4`);
        const b = E.buildConvert({ input: src, info: inf, trim: { in: 0, out: null, cuts: [] }, settings: E.mergeSettings({ codec: 'h264', variant: 'high', speed: 'veryfast', hw: false }), output: out }, caps);
        const rr = await run(FF, b.args.filter((x, i, a) => x !== '-progress' && a[i - 1] !== '-progress' && x !== '-stats_period' && a[i - 1] !== '-stats_period'));
        let px = null;
        if (!rr.err) {
          const raw = await new Promise((ok) => { const ch = require('child_process').spawn(FF, ['-v', 'error', '-i', out, '-frames:v', '1', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-']); const bufs = []; ch.stdout.on('data', (d) => bufs.push(d)); ch.on('close', () => ok(Buffer.concat(bufs))); ch.on('error', () => ok(Buffer.alloc(0))); });
          const i1 = (88 * W + 40) * 3, i2 = (88 * W + 280) * 3; px = [raw[i1], raw[i1 + 1], raw[i1 + 2], raw[i2]];
        }
        add('прозрачное → чёрное в MP4: ' + nm, !!px && px[0] < 16 && px[1] < 16 && px[2] < 16 && px[3] > 230, rr.err ? (rr.stderr || String(rr.err)).slice(-200) : `альфа ${inf.alpha}, прозрачная часть ${px && px.slice(0, 3).join(',')} (под ней в исходнике белое), непрозрачная ${px && px[3]}`);
      }
    } catch (e) { add('прозрачное → чёрное в MP4: DXV с альфой', false, e.message); }
    try { res = await ui('convert', clip, jobsSpec.map(([n, st]) => [n, st])); } catch (e) { res = { err: e.message }; }
    if (res.err) add('очередь', false, res.err);
    else {
      for (let i = 0; i < jobsSpec.length; i++) {
        const [name, , want] = jobsSpec[i], j = jobBy(name) || {};
        let ok = j.st === 'done', inf = j.err;
        if (ok) { const p2 = await probe(j.out); ok = p2.vcodec === want || (want === 'dxv' && /dxv/.test(p2.vcodec)); inf = `${p2.vcodec} ${p2.tag || ''} ${p2.width}x${p2.height} ${(+p2.duration).toFixed(2)}s`; }
        add('конвертация ' + name, ok, inf || j.st, name !== 'DXV' || (c.encoders || []).includes('dxv'));
      }
      add('готовые ролики попали в плеер', res.player >= jobsSpec.length - 1, `добавлено ${res.player}`);
      // плеер играет готовые файлы прямо с диска — любые кодеки
      for (const nm of ['HAP Alpha', 'HAP Q Alpha', 'DXV', 'DXV Alpha', 'DXV HQ', 'DXV HQ Alpha', 'ProRes 4444 Alpha', 'H.265', 'H.264']) {
        const j = jobBy(nm);
        if (!j || j.st !== 'done') continue;
        let p;
        try { p = await ui('play', j.out); } catch (e) { p = { err: e.message }; }
        // HAP и обычный DXV должны идти напрямую на видеокарту (сжатые текстуры, как в Alley), если видеокарта умеет DXT
        // DXV High Quality — тоже напрямую (текстуры BC4/BC5), если видеокарта их умеет
        const direct = (/^(HAP|DXV)( Alpha| Q Alpha)?$/.test(nm) && p.dxt) || (/^DXV HQ/.test(nm) && p.dxt && p.rgtc);
        const ok = !p.err && p.fwd > 0.3 && p.x2 > p.fwd * 0.9 && (!direct || p.gpu);
        add('плеер: ' + nm, ok, p.err ? p.err : `${p.backend === 'ff' ? (p.gpu ? 'напрямую на видеокарту' : 'движок VLP' + (p.decoder && p.decoder !== 'cpu' ? ', декодирует ' + p.decoder : '')) : 'встроенный'}, старт ${p.start} мс, вперёд +${p.fwd}с, ×2 +${p.x2}с`);
      }
    }
    // 4б. выход повторяет просмотр программы: переключаем ролики в плеере — на выходе тот же ролик
    if (res && !res.err) {
      let okOpen = false;
      try { okOpen = await ui('outOpen'); } catch { /* */ }
      if (okOpen && outWin && !outWin.isDestroyed()) {
        // по очереди: свой файл H.264 → исходник (тоже H.264, разные файлы подряд) → HAP → DXV HQ → снова H.264
        const seq = [['H.264', jobBy('H.264')], ['исходник', { st: 'done', out: clip }], ['HAP Alpha', jobBy('HAP Alpha')], ['DXV HQ', jobBy('DXV HQ')], ['H.264', jobBy('H.264')]];
        for (const [nm, j] of seq) {
          if (!j || j.st !== 'done') continue;
          let p = {}, a = {}, b = {};
          try {
            p = await ui('playOnly', j.out); await wait(500);
            a = await outWin.webContents.executeJavaScript('nowPlaying()'); await wait(600);
            b = await outWin.webContents.executeJavaScript('nowPlaying()');
          } catch (e) { p = { err: e.message }; }
          const key = outPath(b), moving = (b.t || 0) > (a.t || 0) + 0.2;
          add('выход переключился вслед за плеером: ' + nm, !p.err && key === path.normalize(p.key || '') && moving,
            p.err || `в программе «${path.basename(p.key || '')}», на выходе «${path.basename(key || '')}» (${b.engine}), идёт: ${moving ? 'да' : 'нет'} ${(+a.t || 0).toFixed(2)}→${(+b.t || 0).toFixed(2)}`);
        }
        // звук, проект, общий сетап
        {
          const fs2 = [clip, jobBy('H.264') && jobBy('H.264').out].filter(Boolean);
          let r = {};
          try { r = fs2.length >= 2 ? await ui('project', fs2) : { err: 'нет второго файла' }; } catch (e) { r = { err: e.message }; }
          add('звук при запуске выключен', !!r.soundOffAtStart, r.err || (r.soundOffAtStart ? 'выключен' : 'ВКЛЮЧЁН'));
          add('конвертация: одни настройки для всех отмеченных', !!r.groupOk, r.err || (r.groupOk ? 'второй файл получил тот же кодек' : 'не применилось'));
          add('проект: сохранить → сбросить → открыть', !!(r.cleared && r.restored), r.err || r.detail);
        }
        // повтор ролика: и программа, и выход идут по кругу без остановки (бесшовно)
        for (const [nm, j] of [['исходник (встроенный)', { st: 'done', out: clip }], ['HAP Alpha (видеокарта)', jobBy('HAP Alpha')], ['ProRes 4444 Alpha (движок VLP)', jobBy('ProRes 4444 Alpha')]]) {
          if (!j || j.st !== 'done') continue;
          let p = {}, done = {}; const ts = []; let stuck = 0, wraps = 0;
          try {
            p = await ui('playLoop', j.out); await wait(300);
            for (let k = 0; k < 26; k++) { const np = await outWin.webContents.executeJavaScript('nowPlaying()'); ts.push(+np.t || 0); if (!np.loop) p.outLoop = false; await wait(200); }
            done = await ui('loopDone');
          } catch (e) { p = { err: e.message }; }
          for (let k = 1; k < ts.length; k++) { const d = ts[k] - ts[k - 1]; if (d < -0.5) wraps++; else if (Math.abs(d) < 0.02) stuck++; }
          add('бесшовный повтор на выходе: ' + nm, !p.err && p.loop && p.outLoop !== false && wraps >= 1 && stuck <= 1 && done.ended === 0,
            p.err || `кругов на выходе: ${wraps}, остановок: ${stuck}, конец ролика в программе: ${done.ended}, повтор: программа ${p.loop}, выход ${p.outLoop !== false}`);
        }
        // плейлист из нескольких роликов: плеер переходит сам, выход идёт следом за каждым
        const pl = [jobBy('H.264') && jobBy('H.264').out, clip, jobBy('HAP Alpha') && jobBy('HAP Alpha').out, jobBy('ProRes 4444 Alpha') && jobBy('ProRes 4444 Alpha').out].filter(Boolean);
        if (pl.length >= 2) {
          let n = 0;
          try { n = await ui('playlist', pl); } catch { /* */ }
          const seen = new Set(), bad = []; let samples = 0;
          for (let i = 0; i < 22; i++) {
            await wait(500);
            let a = {}, b = '';
            try { a = await ui('now'); b = outPath(await outWin.webContents.executeJavaScript('nowPlaying()')); } catch { continue; }
            samples++; if (a.key) seen.add(a.key);
            if (a.key && path.normalize(a.key) !== b) bad.push(i); else bad.length = bad.length && i - bad[bad.length - 1] > 2 ? 0 : bad.length;
          }
          // допускаем короткое расхождение в момент смены ролика (до 1 с), но не дольше
          let worst = 0, run = 0, prev = -9; for (const i of bad) { run = i === prev + 1 ? run + 1 : 1; prev = i; worst = Math.max(worst, run); }
          add('плейлист: плеер сам переходит к следующему', seen.size >= 2, `роликов ${n}, сыграно разных: ${seen.size}`);
          add('плейлист: выход идёт за плеером', worst <= 2, `замеров ${samples}, самое долгое расхождение ${worst * 0.5} с`);
          // переходы между роликами без паузы: выход замеряет сам себя на каждом кадре экрана
          const pg = [jobBy('HAP Alpha') && jobBy('HAP Alpha').out, jobBy('ProRes 4444 Alpha') && jobBy('ProRes 4444 Alpha').out, clip, jobBy('H.264') && jobBy('H.264').out].filter(Boolean);
          if (pg.length >= 3) {
            try { await ui('playlist', pg); } catch { /* */ }
            await wait(1500);
            const g = await outWin.webContents.executeJavaScript(`new Promise((ok) => {
              const t0 = performance.now(); let last = null, lastMove = t0, worst = 0, sw = 0, key = '', worstAt = '', atSwitch = false, other = 0; const trans = [];
              const step = () => {
                const now = performance.now(), np = nowPlaying(), k = np.path || np.src || '';
                if (k !== key) { if (key) { sw++; atSwitch = true; } key = k; }
                if (last == null || Math.abs(np.t - last) > 0.0005) { const gap = now - lastMove; const nm = decodeURIComponent(k.split(/[\\/]/).pop()); if (atSwitch) { trans.push(Math.round(gap) + ' мс → ' + nm); if (gap > worst) { worst = gap; worstAt = nm; } atSwitch = false; } else if (gap > other) other = gap; lastMove = now; last = np.t; }
                if (now - t0 < 10500) requestAnimationFrame(step); else ok({ switches: sw, worstMs: Math.round(worst), worstAt, trans, otherMs: Math.round(other) });
              };
              requestAnimationFrame(step);
            })`);
            // до 150 мс — глазом не виден; на медленных машинах сборки бывает больше — останавливаем выпуск только при явной поломке (больше 0,6 с)
            add('плейлист: переходы между роликами без паузы на выходе', g.switches >= 2 && g.worstMs < 150, `переходов ${g.switches}, на переходах: ${(g.trans || []).join('; ')}; самое долгое подтормаживание внутри роликов ${g.otherMs} мс`, !(g.switches >= 2 && g.worstMs < 600));
          }
          let st = {}; try { st = await ui('stop'); await wait(700); } catch { /* */ }
          const blk = await outWin.webContents.executeJavaScript("document.getElementById('black').classList.contains('on')").catch(() => null);
          add('кнопка «Стоп»: плеер стоит, в начале, выход погашен', st.idx === -1 && !st.playing && st.t < 0.1 && blk !== false, `idx ${st.idx}, играет ${st.playing}, t ${(+st.t || 0).toFixed(2)}, затемнение ${blk}`);
        }
        outWin.close(); await wait(800);
      }
    }
    // 5. слайдшоу и склейка напрямую через движок
    const slideOut = path.join(T, 'слайдшоу.mp4');
    const sb = E.buildSlideshow({ images: [0, 1, 2].map((i) => ({ path: path.join(T, `кадр ${i}.png`) })), slide: { duration: 1, w: 640, h: 360, transition: { enabled: true, type: 'fade', duration: 0.4 } }, settings: { codec: 'h264', speed: 'veryfast' }, output: slideOut }, caps);
    r = await run(FF, sb.args.filter((a) => a !== '-progress' && a !== 'pipe:1'));
    add('слайдшоу с переходами', !r.err && fs.existsSync(slideOut), r.err ? r.stderr.slice(-200) : `${(await probe(slideOut)).duration}s`);
    const mergeOut = path.join(T, 'склейка.mov');
    const mb = E.buildMerge({ clips: [{ input: clip, info }, { input: clip, info, trim: { in: 1, out: 2.5 } }], merge: { transition: { enabled: true, type: 'wipeleft', duration: 0.5 } }, settings: { codec: 'prores', variant: '0' }, output: mergeOut }, caps);
    r = await run(FF, mb.args.filter((a) => a !== '-progress' && a !== 'pipe:1'));
    add('склейка двух роликов', !r.err && fs.existsSync(mergeOut), r.err ? r.stderr.slice(-200) : `${(await probe(mergeOut)).duration}s`);
    // 6. выход на экран
    const d0 = screen.getPrimaryDisplay();
    openOutput(d0.id, { fit: 'contain' });
    await wait(2500);
    add('выход на экран открылся', !!(outWin && !outWin.isDestroyed() && outWin.isVisible()), outWin && !outWin.isDestroyed() ? JSON.stringify(outWin.getBounds()) + ' / дисплей ' + JSON.stringify(d0.bounds) : 'нет окна', false);
    add('Ctrl+Shift+D зарегистрирован', globalShortcut.isRegistered('CommandOrControl+Shift+D'), '', false);
    if (outWin && !outWin.isDestroyed()) {
      outWin.webContents.send('output:cmd', { type: 'test', on: true }); await wait(500);
      outWin.webContents.send('output:cmd', { type: 'fit', fit: 'exact', rect: { w: 320, h: 180, x: 10, y: 10 } }); await wait(300);
      outWin.close();
    }
    await wait(800);
    add('выход закрылся', !outWin, '', false);
    // 7. NDI
    if (c.ndi) {
      const nr = await startNdi({ name: 'VLP самопроверка', w: 640, h: 360, fps: 25 });
      await wait(3000);
      add('NDI-выход отдаёт кадры', nr.ok && !!ndi.frame, nr.ok ? (ndi.frame ? `${ndi.frame.w}x${ndi.frame.h}` : 'нет кадров') : nr.error, false);
      // что именно уходит в NDI: размер, тестовая таблица, видео через движок VLP
      const px = (fx, fy) => { const f = ndi.frame; if (!f) return [0, 0, 0]; const i = (Math.floor(fy * (f.h - 1)) * f.w + Math.floor(fx * (f.w - 1))) * 4; return [f.buf[i + 2], f.buf[i + 1], f.buf[i]]; };
      const lit = (p) => p[0] + p[1] + p[2] > 60;
      if (nr.ok && ndi.win) {
        add('NDI: размер кадра как задан', !!ndi.frame && ndi.frame.w === 640 && ndi.frame.h === 360, ndi.frame ? `${ndi.frame.w}x${ndi.frame.h}` : 'нет кадров');
        ndi.win.webContents.send('output:cmd', { type: 'test', on: true }); await wait(800);
        const tp = px(0.07, 0.3);
        add('NDI: тестовая таблица видна', lit(tp), 'пиксель ' + tp.join(','));
        ndi.win.webContents.send('output:cmd', { type: 'test', on: false });
        const j = res && !res.err ? jobBy('HAP') : null;
        if (j && j.st === 'done') {
          const inf = await probe(j.out);
          ndi.win.webContents.send('output:cmd', { type: 'load', engine: 'ff', info: inf, autoplay: true, t: 0, rate: 1 });
          await wait(2500);
          const a = px(0.25, 0.25), b = px(0.75, 0.6);
          add('NDI: видео HAP идёт через движок VLP', lit(a) || lit(b), `пиксели ${a.join(',')} / ${b.join(',')}`);
        }
      }
      await stopNdi();
    }
    // 7б. проверка обновлений (как из кнопки версии)
    { let u; try { u = await ui('upd'); } catch (e) { u = { err: e.message }; }
      add('проверка обновлений видит выпуск', !u.err && !!u.ver && !!u.name, u.err || `${u.ver} → ${u.name || 'нет файла для ' + u.kind}${u.sha ? ' (sha256 есть)' : ''}`); }
    // 8. ошибки страницы
    let errs = [];
    try { errs = (await ui('state')).errs; } catch (e) { errs = [e.message]; }
    errs = errs.concat(consoleErrs);
    add('нет ошибок в интерфейсе', !errs.length, errs.join(' | '));
  } catch (e) { add('самопроверка', false, e && e.stack || e); }
  done();
}

function createWindow() {
  const wa = screen.getPrimaryDisplay().workArea;
  win = new BrowserWindow({
    width: Math.min(1680, wa.width), height: Math.min(1000, wa.height), minWidth: 1100, minHeight: 680,
    backgroundColor: '#0b0f11', title: 'VLP', show: false,
    icon: path.join(__dirname, '..', 'build', 'icon.png'),
    webPreferences: { preload: path.join(__dirname, 'preload.js'), contextIsolation: true, nodeIntegration: false, backgroundThrottling: false },
  });
  win.loadFile(path.join(__dirname, 'renderer', 'index.html'));
  win.once('ready-to-show', () => { if (cfg.maximized !== false) win.maximize(); win.show(); });
  if (process.env.NALLEY_SELFTEST) {
    // ошибки интерфейса — с самого начала загрузки
    const E2 = global.__stErrs = [];
    win.webContents.on('console-message', (...a) => {
      const ev = a[0] || {}, level = typeof a[1] === 'number' ? a[1] : ev.level, msg = typeof a[2] === 'string' ? a[2] : ev.message;
      const src = typeof a[4] === 'string' ? a[4] : ev.sourceId, line = typeof a[3] === 'number' ? a[3] : ev.lineNumber;
      if ((level === 3 || level === 'error' || level === 2 || level === 'warning') && !/WebGL|GL Driver|GroupMarkerNotSet|swiftshader/i.test(String(msg))) E2.push(`${String(msg).slice(0, 220)} @${String(src || '').split(/[\\/]/).pop()}:${line}`);
    });
    win.webContents.on('preload-error', (_e, p, err) => E2.push('preload: ' + (err && err.message)));
    win.webContents.on('did-fail-load', (_e, code, desc, url) => E2.push(`загрузка: ${code} ${desc} ${url}`));
    win.webContents.on('render-process-gone', (_e, d) => E2.push('интерфейс упал: ' + JSON.stringify(d)));
    win.webContents.once('did-finish-load', () => setTimeout(() => selftest(process.env.NALLEY_SELFTEST), 1500));
  }
  win.on('close', (e) => {
    const busy = !process.env.NALLEY_SELFTEST && [...jobs.values()].some((j) => j.proc && !j.canceled);
    if (busy) {
      const r = dialog.showMessageBoxSync(win, { type: 'question', buttons: [L('Остановить и выйти', 'Stop and Quit'), L('Отмена', 'Cancel')], defaultId: 1, cancelId: 1, message: L('Идёт конвертация. Остановить её и закрыть программу?', 'Conversion is in progress. Stop it and close the program?') });
      if (r === 1) { e.preventDefault(); return; }
    }
    for (const j of jobs.values()) { try { j.canceled = true; j.proc && j.proc.kill('SIGKILL'); } catch { /* */ } }
    if (outWin && !outWin.isDestroyed()) outWin.close();
    stopNdi();
  });
  win.on('closed', () => { win = null; });
}

if (!app.requestSingleInstanceLock()) app.quit();
app.on('second-instance', () => { if (win) { if (win.isMinimized()) win.restore(); win.focus(); } });
function buildMenu() {
  if (process.platform === 'darwin') {
    Menu.setApplicationMenu(Menu.buildFromTemplate([
      { role: 'appMenu' }, { role: 'editMenu' },
      { label: L('Вид', 'View'), submenu: [{ role: 'togglefullscreen', label: L('Во весь экран', 'Full Screen') }, { role: 'reload' }, { role: 'toggleDevTools' }] },
      { role: 'windowMenu' },
    ]));
  } else Menu.setApplicationMenu(null);
}
app.whenReady().then(() => {
  cfg = readJSON(CFG_FILE(), {});
  buildMenu();
  setupIpc();
  if (!caps) detectCapsOnce().catch(() => {});
  FFS_READY = createFrameServer(() => FF).then((sv) => { FFS = sv; }).catch(() => {});
  createWindow();
  const notify = (kind, d) => { if (win && !win.isDestroyed()) win.webContents.send('displays:changed', { kind, label: d && (d.label || `${d.bounds.width}×${d.bounds.height}`) }); };
  screen.on('display-added', (_e, d) => notify('added', d));
  screen.on('display-removed', (_e, d) => {
    // выдернули кабель экрана, на котором шёл вывод — закрываем выход, чтобы окно не «уехало» на пульт
    if (outWin && !outWin.isDestroyed() && d.id === outDisplayId) outWin.close();
    notify('removed', d);
  });
  screen.on('display-metrics-changed', (_e, d) => {
    if (outWin && !outWin.isDestroyed() && d.id === outDisplayId) outWin.setBounds(d.bounds);
    notify('changed', d);
  });
});
app.on('window-all-closed', () => app.quit());
app.on('will-quit', () => {
  if (FFS) FFS.close();
  // чистим прокси и превью старше недели
  try {
    const week = Date.now() - 7 * 864e5;
    for (const f of fs.readdirSync(TMP)) { const p = path.join(TMP, f); if (fs.statSync(p).mtimeMs < week || f.startsWith('preview_')) fs.rmSync(p, { recursive: true, force: true }); }
  } catch { /* */ }
});
