'use strict';
/* VLP — интерфейс */
// `api` — глобальное имя от моста Electron (contextBridge); своё объявление здесь запрещено (оно неизменяемое)
// ошибки страницы собираются для самопроверки
window.__errs = [];
window.addEventListener('error', (e) => window.__errs.push(String(e.message || e)));
window.addEventListener('unhandledrejection', (e) => window.__errs.push('promise: ' + String(e.reason && e.reason.message || e.reason)));
let CAT = null, CAPS = null, USER_PRESETS = [], PLATFORM = '';

// ───────────────────────── утилиты ─────────────────────────
const $ = (id) => document.getElementById(id);
function h(tag, props, ...kids) {
  const el = document.createElement(tag);
  for (const [k, v] of Object.entries(props || {})) {
    if (v == null || v === false) continue;
    if (k === 'class') el.className = v;
    else if (k === 'style' && typeof v === 'object') Object.assign(el.style, v);
    else if (k.startsWith('on')) el.addEventListener(k.slice(2), v);
    else if (k === 'html') el.innerHTML = v;
    else if (k in el && k !== 'list' && typeof v !== 'string') el[k] = v;
    else el.setAttribute(k, v === true ? '' : v);
  }
  for (const c of kids.flat(9)) if (c != null && c !== false) el.append(c.nodeType ? c : document.createTextNode(String(c)));
  return el;
}
const uid = () => Math.random().toString(36).slice(2, 10);
const clone = (o) => JSON.parse(JSON.stringify(o));
const clamp = (n, a, b) => Math.min(b, Math.max(a, n));
function fmtTime(t, frac = true) {
  t = Math.max(0, Number(t) || 0);
  const hh = Math.floor(t / 3600), mm = Math.floor((t % 3600) / 60), ss = t % 60;
  const s = frac ? ss.toFixed(2).padStart(5, '0') : String(Math.floor(ss)).padStart(2, '0');
  return (hh ? hh + ':' : '') + String(mm).padStart(2, '0') + ':' + s;
}
function parseTime(str) {
  if (typeof str === 'number') return str;
  const p = String(str).trim().replace(',', '.').split(':').map(Number);
  if (p.some((x) => !Number.isFinite(x))) return null;
  return p.reduce((acc, x) => acc * 60 + x, 0);
}
const fmtSize = (b) => (b >= 1e9 ? (b / 1e9).toFixed(2) + ' ГБ' : b >= 1e6 ? (b / 1e6).toFixed(1) + ' МБ' : Math.round(b / 1e3) + ' КБ');
const baseName = (p) => String(p).split(/[\\/]/).pop();
const stem = (p) => baseName(p).replace(/\.[^.]+$/, '');
const IMG_RE = /\.(png|jpe?g|tiff?|bmp|webp|tga|exr|dpx|heic)$/i;
const AUD_RE = /\.(mp3|wav|aiff?|m4a|aac|flac|ogg|opus)$/i;
const store = {
  get(k, d) { try { const v = localStorage.getItem('konv.' + k); return v == null ? d : JSON.parse(v); } catch { return d; } },
  set(k, v) { try { localStorage.setItem('konv.' + k, JSON.stringify(v)); } catch { /* без хранилища */ } },
};
function toast(msg, kind = '', ms = 4500) {
  const t = h('div', { class: 'toast ' + kind }, msg);
  $('toasts').append(t);
  setTimeout(() => t.remove(), ms);
}
function modal(build) {
  const box = $('modalBox');
  box.innerHTML = '';
  const close = () => { $('modal').hidden = true; };
  build(box, close);
  $('modal').hidden = false;
  $('modal').onclick = (e) => { if (e.target === $('modal')) close(); };
  return close;
}
function ask(title, value) {
  return new Promise((res) => {
    modal((box, close) => {
      const inp = h('input', { type: 'text', value: value || '' });
      const ok = () => { close(); res(inp.value.trim() || null); };
      inp.addEventListener('keydown', (e) => { if (e.key === 'Enter') ok(); if (e.key === 'Escape') { close(); res(null); } });
      box.append(h('h2', {}, title), inp, h('div', { class: 'row', style: { display: 'flex', gap: '8px', marginTop: '14px', justifyContent: 'flex-end' } },
        h('button', { class: 'btn ghost', onclick: () => { close(); res(null); } }, 'Отмена'), h('button', { class: 'btn', onclick: ok }, 'Сохранить')));
      setTimeout(() => inp.focus(), 30);
    });
  });
}

// ───────────────────────── состояние ─────────────────────────
const S = {
  mode: 'convert',
  convert: { items: [], sel: null },
  slides: {
    items: [], sel: null, outName: 'Слайдшоу', settings: null,
    cfg: { mode: 'slides', duration: 5, fps: 25, w: 1920, h: 1080, fit: 'fit', bg: 'transparent', scaler: 'lanczos',
      transition: { enabled: true, type: 'fade', duration: 1 }, fadeIn: 0, fadeOut: 0,
      audio: { path: '', loop: true, fadeIn: 0, fadeOut: 2, volume: 0 } },
  },
  merge: {
    items: [], sel: null, outName: 'Склейка', settings: null,
    cfg: { sizeMode: 'first', preset: '1920x1080', w: 1920, h: 1080, fps: 0, fit: 'fit', bg: 'black', scaler: 'lanczos',
      transition: { enabled: false, type: 'fade', duration: 1 } },
  },
  player: makePlayerState(),
  queue: [], parallel: 'auto', running: true,
  out: { open: false, display: null, info: null, fit: 'contain', black: false, test: false },
  ndi: { on: false, name: 'VLP', size: '1920x1080', fps: 25, fit: 'contain', alpha: false, conns: 0, fullName: '' },
  big: false,
  closed: store.get('closedSecs', {}),
};
const cur = () => S[S.mode];
const S_DEF = JSON.parse(JSON.stringify({ slides: S.slides.cfg, merge: S.merge.cfg })); // заводские — для «Нового проекта»
S.sound = false; // общий выключатель звука: при каждом запуске выключен, чтобы звук случайно не ушёл в зал
S.convert.group = true; // настройки меняются сразу у всех отмеченных файлов
// Плеер: несколько плейлистов (вкладки). items/sel — у открытого; idx — номер ролика «в эфире»,
// если в эфире открытый плейлист (иначе -1). Играть может один плейлист, смотреть/править — другой.
function makePlayerState() {
  const first = { id: 'pl1', name: 'Плейлист 1', items: [], sel: null };
  const p = { lists: [first], cur: first.id, live: null, liveIdx: -1, loop: 'all', auto: true, gap: 0 };
  const L = () => p.lists.find((x) => x.id === p.cur) || p.lists[0];
  Object.defineProperties(p, {
    items: { get: () => L().items, set: (v) => { L().items = v; }, enumerable: false },
    sel: { get: () => L().sel, set: (v) => { L().sel = v; }, enumerable: false },
    idx: { get: () => (p.live === p.cur ? p.liveIdx : -1), set: (v) => { p.liveIdx = v; p.live = v >= 0 ? p.cur : null; }, enumerable: false },
  });
  return p;
}
const curList = () => S.player.lists.find((x) => x.id === S.player.cur) || S.player.lists[0];
const liveList = () => S.player.lists.find((x) => x.id === S.player.live) || null;
const liveItem = () => { const L = liveList(); return L && S.player.liveIdx >= 0 ? L.items[S.player.liveIdx] : null; };
// новый файл: простой режим (всё как у исходника, самое быстрое кодирование) + последний выбранный кодек и папка.
// Размер, частота, обрезка и прочее с прошлого файла НЕ переносятся — их пользователь задаёт сам.
const KEEP_KEYS = ['codec', 'variant', 'container', 'output'];
function defaultSettings() {
  const last = store.get('lastSettings', {}) || {}, d = clone(CAT.DEFAULT_SETTINGS);
  for (const k of KEEP_KEYS) if (last[k] != null) d[k] = clone(last[k]);
  return d;
}
// настройки совпадают с простым режимом для своего кодека?
function isSimple(s) {
  const d = fixSettings(Object.assign(clone(CAT.DEFAULT_SETTINGS), { codec: s.codec, variant: s.variant, container: s.container, output: s.output }));
  const canon = (v) => (Array.isArray(v) ? v.map(canon) : v && typeof v === 'object' ? Object.keys(v).sort().reduce((o, k) => { o[k] = canon(v[k]); return o; }, {}) : v);
  const strip = (x) => { const y = clone(x); delete y.output; delete y.stillDur; return JSON.stringify(canon(y)); };
  return strip(fixSettings(clone(s))) === strip(d);
}

// ───────────────────────── кодеки ─────────────────────────
const codecById = (id) => CAT.CODECS.find((c) => c.id === id) || CAT.CODECS[0];
// в списках показываем только то, что эта сборка умеет (DXV и HAP — всегда: их варианты добавляются)
function variantShown(cd, v) { return variantOk(v) || cd.id === 'dxv' || cd.id === 'hap'; }
function variantOk(v) { return !v.blocked && v.encoder && CAPS.encoders.includes(v.encoder); }
function variantWhy(v) {
  if (v.blocked) return v.blocked;
  if (!v.encoder || !CAPS.encoders.includes(v.encoder)) {
    if (v.encoder === 'hevc_videotoolbox') return 'H.265 с альфой кодирует только видеочип Apple — доступно на Mac.';
    if (v.encoder === 'hap') return 'В этой сборке ffmpeg нет HAP (нужна библиотека snappy).';
    if (v.encoder === 'dxv') return 'В этой сборке ffmpeg нет кодировщика DXV (нужен ffmpeg 7.0 или новее).';
    return `В этой сборке ffmpeg нет кодировщика ${v.encoder}.`;
  }
  return '';
}
function codecOk(c) { return c.variants.some(variantOk); }
function settingsLabel(s) {
  const c = codecById(s.codec);
  const v = c.variants.find((x) => x.id === s.variant) || c.variants[0];
  return `${c.name} · ${v.name}`;
}
function outExt(s) {
  const c = codecById(s.codec);
  const v = c.variants.find((x) => x.id === s.variant) || c.variants[0];
  if (v.onlyMov) return 'mov';
  return c.containers.includes(s.container) ? s.container : c.containers[0];
}
function fixSettings(s) {
  const c = codecById(s.codec);
  let v = c.variants.find((x) => x.id === s.variant);
  // вариант по умолчанию при выборе кодека: для ProRes — 422 HQ (качество как у мастер-файла, а не Proxy)
  const DEF_V = { prores: '3' };
  if (!v) { v = c.variants.find((x) => x.id === DEF_V[c.id] && variantOk(x)) || c.variants.find(variantOk) || c.variants[0]; s.variant = v.id; }
  if (!c.containers.includes(s.container)) s.container = c.containers[0];
  return s;
}

// ───────────────────────── добавление файлов ─────────────────────────
async function probeMany(paths, onEach) {
  const queue = paths.slice();
  const workers = Array.from({ length: Math.min(3, queue.length) }, async () => {
    while (queue.length) { const p = queue.shift(); const info = await api.probe(p); onEach(p, info); }
  });
  await Promise.all(workers);
}
async function addPaths(paths, target, opt = {}) {
  // добавленный файл не запускается сам: показывается стоп-кадром (в плеере — заставка), пуск — «Плей» или двойной клик
  const autoplay = opt.autoplay === true;
  // файлы плейлистов (.m3u8 / .m3u) открываются новыми вкладками плеера
  const prj = paths.filter((x) => /\.vlp$/i.test(x));
  if (prj.length) { paths = paths.filter((x) => !/\.vlp$/i.test(x)); await openProjectFile(await api.projectRead(prj[0])); if (!paths.length) return; }
  const pls = paths.filter((x) => PL_RE.test(x));
  if (pls.length) { paths = paths.filter((x) => !PL_RE.test(x)); for (const f of pls) await openPlaylistFile(await api.playlistRead(f)); if (!paths.length) return; }
  paths = await api.expand(paths);
  if (!paths.length) return;
  const imgs = paths.filter((p) => IMG_RE.test(p));
  const auds = paths.filter((p) => AUD_RE.test(p));
  const vids = paths.filter((p) => !IMG_RE.test(p) && !AUD_RE.test(p));
  let mode = target || S.mode;
  if (mode === 'queue') mode = 'convert';
  if (mode === 'slides') {
    if (imgs.length) await addImages(imgs);
    if (auds.length) { S.slides.cfg.audio.path = auds[0]; renderSettings(); toast('Музыка: ' + baseName(auds[0])); }
    if (vids.length) toast('Видео в режиме «Из картинок» не добавляются — перейдите в «Конвертацию» или «Склейку».');
    return;
  }
  // много картинок без видео — это кадры анимации: в «Из картинок»; одна-несколько — неподвижные клипы прямо в конвертации
  if (mode === 'convert' && imgs.length > 8 && !vids.length) { setMode('slides'); await addImages(imgs); toast('Картинки добавлены в режим «Из картинок»'); return; }
  const list = vids.concat(imgs); // картинки — неподвижные клипы во всех разделах
  if (!list.length) return;
  const st = mode === 'player' && opt.list ? opt.list : S[mode];
  const visible = () => S.mode === mode && (mode !== 'player' || st === curList() || st === S.player);
  const items = list.map((p) => {
    const it = { id: uid(), path: p, info: null, thumb: '', loading: true, trim: { in: 0, out: null, cuts: [] } };
    if (mode === 'convert') { it.settings = fixSettings(defaultSettings()); it.outName = stem(p); it.checked = true; }
    // из файла проекта: настройки, обрезка, имя, галочка
    const sv = opt.props ? takeProp(opt.props, p) : null;
    if (sv) {
      if (sv.trim) it.trim = Object.assign({ in: 0, out: null, cuts: [] }, sv.trim);
      if (mode === 'convert') { if (sv.settings) it.settings = fixSettings(Object.assign(defaultSettings(), sv.settings)); if (sv.outName) it.outName = sv.outName; it.checked = sv.checked !== false; }
      if (sv.stillDur) it.stillDur = sv.stillDur;
    }
    return it;
  });
  st.items.push(...items);
  // перетащил — сразу показываем первый новый файл (в плеере — только выделяем)
  if (!st.sel || autoplay || mode !== 'player') st.sel = items[0].id;
  let started = false;
  if (visible()) renderList();
  await probeMany(list, (p, info) => {
    const it = items.find((x) => x.path === p && x.loading);
    if (!it) return;
    it.loading = false;
    if (info.error || (!info.width && !info.isImage)) { it.error = info.error || 'Не видео'; it.info = info; }
    else { it.info = info; it.thumb = info.thumb; }
    if (!it.error && info.isImage && (mode === 'convert' || mode === 'merge')) stillInfo(it, mode === 'merge' ? 5 : 10);
    if (visible()) renderList();
    if (st.sel === it.id && visible() && !it.error) {
      if (autoplay && mode === 'player' && !started) { started = true; playIndex(st.items.indexOf(it), st === S.player ? undefined : st); }
      else selectItem(it.id, true, autoplay && !started && mode !== 'player');
      started = true;
    }
  });
  const bad = items.filter((x) => x.error);
  if (bad.length) toast(`Не удалось прочитать: ${bad.map((b) => baseName(b.path)).join(', ')}`, 'err');
  renderSettings();
}
// картинка в конвертации: неподвижный клип заданной длительности (по умолчанию 10 с)
function stillInfo(it, def = 10) {
  const d = clamp(Number(it.settings ? it.settings.stillDur : it.stillDur) || def, 0.04, 3600);
  if (it.settings) it.settings.stillDur = d; else it.stillDur = d;
  it.info = Object.assign({}, it.info, { duration: d, fps: it.info.fps > 0 && it.info.fps <= 120 ? it.info.fps : 25, isImage: true, hasAudio: false });
  it.trim = { in: 0, out: null, cuts: [] };
}
const stillCfg = (it) => ({ w: it.info.width || 1920, h: it.info.height || 1080, bg: 'transparent', fit: 'fit', scaler: 'lanczos' });
async function addImages(paths) {
  const st = S.slides;
  const items = [];
  for (const p of paths) items.push({ id: uid(), path: p, url: await api.url(p), duration: 0 });
  st.items.push(...items);
  if (!st.sel) st.sel = items[0].id;
  if (st.items.length === items.length && items.length > 0) st.outName = stem(paths[0]).replace(/[_\s-]*\d+$/, '') || 'Слайдшоу';
  if (items.length >= 60 && st.cfg.mode !== 'sequence') toast('Много картинок. Если это кадры анимации — включите режим «Секвенция кадров».', '', 8000);
  renderList(); renderSettings(); selectItem(st.sel, true);
}

// ───────────────────────── список (колонка 1) ─────────────────────────
function listButtons() {
  const add = (kind, label) => h('button', { class: 'btn sm', onclick: async () => addPaths(await api.open(kind)) }, label);
  if (S.mode === 'slides') {
    return [add('images', '+ Картинки'),
      h('button', { class: 'btn sm ghost', title: 'Сортировать по имени', onclick: () => { S.slides.items.sort((a, b) => a.path.localeCompare(b.path, undefined, { numeric: true })); renderList(); } }, 'А→Я'),
      h('button', { class: 'btn sm ghost', title: 'Обратный порядок', onclick: () => { S.slides.items.reverse(); renderList(); } }, '⇅'),
      h('button', { class: 'btn sm ghost', title: 'Очистить', onclick: () => { S.slides.items = []; S.slides.sel = null; renderList(); renderSettings(); V.clear(); } }, '✕')];
  }
  if (S.mode === 'player') {
    return [add('video', '+ Добавить'), h('button', { class: 'btn sm ghost', title: 'Очистить открытый плейлист', onclick: () => {
      const p = S.player; if (p.live === p.cur) stopPlay();
      p.items = []; p.sel = null; renderList(); if (!p.live) V.clear();
    } }, '✕')];
  }
  if (S.mode === 'convert' && S.convert.items.length) {
    const its = S.convert.items, n = its.filter((x) => x.checked !== false).length;
    const cb = h('input', { type: 'checkbox', checked: n === its.length, onchange: (e) => { for (const x of its) x.checked = e.target.checked; renderList(); renderSettings(); renderFoot(); } });
    cb.indeterminate = n > 0 && n < its.length;
    var all = h('label', { class: 'chkall', title: 'Отметить все файлы / снять отметку со всех' }, cb, h('span', {}, 'Все'), h('b', {}, `${n}/${its.length}`));
  }
  return [add('video', '+ Добавить'), all || null, h('button', { class: 'btn sm ghost', title: 'Очистить список', onclick: () => { cur().items = []; cur().sel = null; renderList(); renderSettings(); V.clear(); } }, '✕')];
}
function renderList() {
  if (S.mode === 'queue') return;
  const st = cur();
  $('listTitle').textContent = { convert: 'Файлы', slides: 'Картинки', merge: 'Ролики для склейки', player: 'Плейлисты' }[S.mode] + (S.mode !== 'player' && st.items.length ? ` (${st.items.length})` : '');
  $('listActions').replaceChildren(...listButtons());
  const body = $('listBody');
  body.replaceChildren();
  if (!st.items.length) {
    body.append(h('div', { class: 'empty-note' }, S.mode === 'slides' ? 'Перетащите сюда PNG / JPG или папку с кадрами' : 'Перетащите сюда видео'));
  }
  st.items.forEach((it, i) => body.append(itemEl(it, i)));
  renderPlTabs();
  renderFoot();
  updEmpty();
}
// заставка VLP: видна, когда в просмотре ничего нет; подсказка «перетащите» — только при пустом списке
function updEmpty() {
  const st = cur();
  $('stageEmpty').hidden = !!V.item;
  const has = !!(st && st.items && st.items.length);
  $('stageEmpty').querySelector('.splash-hint').hidden = has;
  if (!V.item) $('vTitle').textContent = has ? '' : 'Перетащите файлы в окно';
}
function itemEl(it, i) {
  const st = cur();
  const mode = S.mode;
  const info = it.info || {};
  const meta = h('div', { class: 'meta' });
  const thumbStyle = { backgroundImage: it.thumb ? `url("${it.thumb}")` : mode === 'slides' ? `url("${it.url}")` : '' };
  if (mode === 'slides') thumbStyle.background = `center/contain no-repeat url("${it.url}"), var(--alpha-checker)`;
  if ((info.alpha || info.isImage) && it.thumb) thumbStyle.background = `center/cover no-repeat url("${it.thumb}"), var(--alpha-checker)`;
  const th = h('div', { class: 'th', style: thumbStyle });
  if (mode === 'merge' || mode === 'player' || mode === 'slides') th.append(h('span', { class: 'num' }, i + 1));
  if (mode === 'slides') {
    const durIn = h('input', { type: 'number', class: 'durin', min: 0.04, step: 0.1, placeholder: String(S.slides.cfg.duration), value: it.duration || '',
      onclick: (e) => e.stopPropagation(), onchange: (e) => { it.duration = Number(e.target.value) || 0; renderFoot(); } });
    meta.append(h('b', {}, baseName(it.path)), S.slides.cfg.mode === 'sequence' ? h('div', {}, 'кадр ' + i) : h('div', { class: 'inline' }, 'Длительность, с:', durIn));
  } else if (it.loading) meta.append(h('b', {}, baseName(it.path)), h('div', {}, 'Читаю…'));
  else if (it.error) meta.append(h('b', {}, baseName(it.path)), h('div', { class: 'no' }, it.error));
  else {
    if (info.duration) th.append(h('span', { class: 'dur' }, fmtTime(info.duration, false)));
    meta.append(h('b', {}, baseName(it.path)),
      h('div', {}, (info.vcodecLong || info.vcodec || '').replace(/\s*\(.*$/, '') + (info.tag && info.tag !== '[0][0][0][0]' ? ` (${info.tag})` : '') + (info.dxv ? ' · ' + info.dxv : '')),
      h('div', {}, `${info.width} × ${info.height}  ${info.fps ? (+info.fps).toFixed(info.fps % 1 ? 2 : 0) + ' FPS' : ''}`),
      h('div', {}, `${info.duration ? fmtTime(info.duration) : ''}${info.size ? ', ' + fmtSize(info.size) : ''}${info.hasAudio ? ' · 🔈' : ''}${info.alpha ? ' · α' : ''}`));
    const tr = trimInfo(it);
    if (tr && mode !== 'player' && !info.isImage) meta.append(h('div', { class: 'trimInfo' }, tr));
    if (mode === 'merge' && info.isImage) meta.append(h('div', { class: 'inline' }, 'Длительность, с:', h('input', { type: 'number', class: 'durin', min: 0.04, step: 0.5, value: it.stillDur || 5,
      onclick: (e) => e.stopPropagation(), onchange: (e) => { it.stillDur = Number(e.target.value) || 5; stillInfo(it, 5); renderList(); renderFoot(); } })));
    if (mode === 'convert') meta.append(h('div', { class: 'out' }, '» ' + it.outName + '.' + outExt(it.settings), h('br'), settingsLabel(it.settings)));
  }
  const el = h('div', {
    class: 'item' + (st.sel === it.id ? ' sel' : '') + (mode === 'player' && S.player.idx === i ? ' playing' : ''),
    draggable: mode !== 'convert' ? 'true' : null,
    onclick: () => selectItem(it.id),
    ondblclick: () => { if (mode === 'player') playIndex(i); },
  }, th, meta,
  h('button', { class: 'x', title: 'Убрать', onclick: (e) => { e.stopPropagation(); removeItem(it.id); } }, '✕'));
  if (mode === 'convert') el.append(h('input', { type: 'checkbox', class: 'chk', checked: it.checked !== false, title: 'Конвертировать этот файл', onclick: (e) => e.stopPropagation(), onchange: (e) => { it.checked = e.target.checked; renderFoot(); renderListHead(); renderSettings(); } }));
  if (mode !== 'convert') {
    el.addEventListener('dragstart', (e) => { e.dataTransfer.setData('text/konv', it.id); e.dataTransfer.effectAllowed = 'move'; });
    el.addEventListener('dragover', (e) => { if (e.dataTransfer.types.includes('text/konv')) { e.preventDefault(); el.classList.add('dragover'); } });
    el.addEventListener('dragleave', () => el.classList.remove('dragover'));
    el.addEventListener('drop', (e) => {
      const id = e.dataTransfer.getData('text/konv');
      if (!id) return;
      e.preventDefault(); e.stopPropagation();
      const arr = st.items, from = arr.findIndex((x) => x.id === id), to = arr.findIndex((x) => x.id === it.id);
      if (from < 0 || to < 0 || from === to) return;
      const playingId = S.player.idx >= 0 && S.player.items[S.player.idx] ? S.player.items[S.player.idx].id : null;
      arr.splice(to, 0, arr.splice(from, 1)[0]);
      if (mode === 'player' && playingId) S.player.idx = S.player.items.findIndex((x) => x.id === playingId);
      renderList();
    });
  }
  return el;
}
function trimInfo(it) {
  const t = it.trim; const D = it.info && it.info.duration;
  if (!t || !D) return '';
  const parts = [];
  if (t.in > 0 || (t.out != null && t.out < D - 0.01)) parts.push(`✂ ${fmtTime(t.in)}–${fmtTime(t.out == null ? D : t.out)}`);
  if (t.cuts && t.cuts.length) parts.push(`вырезок: ${t.cuts.length}`);
  if (!parts.length) return '';
  return parts.join(' · ') + ` → ${fmtTime(keptDuration(it))}`;
}
function keptDuration(it) {
  const D = it.info ? it.info.duration : 0;
  const t = it.trim || {};
  const a = t.in || 0, b = t.out == null ? D : t.out;
  const ranges = [[a, b]];
  const cuts = (t.cuts || []).slice().sort((x, y) => x.start - y.start);
  let total = 0, curPos = a;
  for (const c of cuts) { if (c.end <= curPos) continue; if (c.start >= b) break; if (c.start > curPos) total += Math.min(c.start, b) - curPos; curPos = Math.max(curPos, c.end); }
  if (curPos < b) total += b - curPos;
  return ranges.length ? total : 0;
}
function removeItem(id) {
  const st = cur();
  const i = st.items.findIndex((x) => x.id === id);
  if (i < 0) return;
  st.items.splice(i, 1);
  if (S.mode === 'player') { if (S.player.idx === i) { S.player.idx = -1; } else if (S.player.idx > i) S.player.idx--; }
  if (st.sel === id) { st.sel = st.items[Math.min(i, st.items.length - 1)] ? st.items[Math.min(i, st.items.length - 1)].id : null; if (st.sel) selectItem(st.sel, true); else if (!(S.mode === 'player' && S.player.live)) V.clear(); }
  renderList(); renderSettings();
}
function selectItem(id, force, autoplay) {
  const st = cur();
  if (st.sel === id && !force && V.item && V.item.id === id) return;
  st.sel = id;
  const it = st.items.find((x) => x.id === id);
  document.querySelectorAll('#listBody .item').forEach((el, i) => el.classList.toggle('sel', st.items[i] && st.items[i].id === id));
  if (!it) return;
  if (S.mode === 'slides') V.showImage(it);
  else if (S.mode === 'player') { /* выбор в плеере не запускает воспроизведение — двойной клик; пока ничего не играет, в просмотре заставка VLP */ if (!S.player.live && V.item) V.clear(); }
  else if (it.info && !it.error && it.info.isImage) V.showImage({ id: it.id, path: it.path, url: it.info.url, cfg: stillCfg(it) });
  else if (it.info && !it.error) V.showVideo(it, { autoplay: !!autoplay });
  if (S.mode === 'convert') renderSettings();
}
function renderFoot() {
  const f = $('listFoot');
  f.replaceChildren();
  const st = cur();
  if (S.mode === 'convert') {
    const n = st.items.filter((x) => x.checked !== false && x.info && !x.error).length;
    f.append(h('button', { class: 'btn primary', disabled: !n, onclick: enqueueConvert }, `В очередь: ${n} ${plural(n, 'файл', 'файла', 'файлов')}`));
  } else if (S.mode === 'slides') {
    const tot = slidesDuration();
    f.append(h('div', { class: 'dim', style: { textAlign: 'center' } }, `${st.items.length} ${plural(st.items.length, 'картинка', 'картинки', 'картинок')} · итог ${fmtTime(tot)}`));
    f.append(h('div', { class: 'row2' },
      h('button', { class: 'btn ghost', disabled: !st.items.length, onclick: previewSlides }, '▶ Предпросмотр'),
      h('button', { class: 'btn primary', disabled: !st.items.length, onclick: enqueueSlides }, 'В очередь')));
  } else if (S.mode === 'merge') {
    const ok = st.items.filter((x) => x.info && !x.error);
    let tot = ok.reduce((t, x) => t + keptDuration(x), 0);
    const tr = S.merge.cfg.transition;
    if (tr.enabled && ok.length > 1) tot -= (ok.length - 1) * tr.duration;
    f.append(h('div', { class: 'dim', style: { textAlign: 'center' } }, `${ok.length} ${plural(ok.length, 'ролик', 'ролика', 'роликов')} · итог ≈ ${fmtTime(Math.max(0, tot))}`));
    f.append(h('div', { class: 'row2' },
      h('button', { class: 'btn ghost', disabled: ok.length < 1, onclick: previewMerge }, '▶ Предпросмотр'),
      h('button', { class: 'btn primary', disabled: ok.length < 2, onclick: enqueueMerge }, 'Склеить в один')));
  } else if (S.mode === 'player') {
    f.append(playerPanel());
  }
}
function plural(n, a, b, c) { const m10 = n % 10, m100 = n % 100; return m10 === 1 && m100 !== 11 ? a : m10 >= 2 && m10 <= 4 && (m100 < 12 || m100 > 14) ? b : c; }

// ───────────────────────── панель настроек (колонка 2) ─────────────────────────
function sec(id, title, ...kids) {
  const closed = !!S.closed[id];
  const el = h('div', { class: 'sec' + (closed ? ' closed' : '') },
    h('h3', { onclick: () => { S.closed[id] = !S.closed[id]; store.set('closedSecs', S.closed); el.classList.toggle('closed'); } }, title, h('span', { class: 'tg' }, closed ? '▸' : '▾')),
    ...kids);
  return el;
}
const field = (label, input, hint, warn) => h('div', { class: 'f' }, label ? h('label', {}, label) : null, input, hint ? h('div', { class: 'hint' }, hint) : null, warn ? h('div', { class: 'warn' }, warn) : null);
function sel(value, options, onchange, attrs = {}) {
  const s = h('select', Object.assign({ onchange: (e) => onchange(e.target.value) }, attrs));
  for (const o of options) {
    if (o.group) { const g = h('optgroup', { label: o.group }); o.items.forEach((x) => g.append(h('option', { value: x.v, disabled: x.disabled }, x.t))); s.append(g); }
    else s.append(h('option', { value: o.v, disabled: o.disabled }, o.t));
  }
  s.value = String(value);
  return s;
}
const numIn = (value, onchange, attrs = {}) => h('input', Object.assign({ type: 'number', value, onchange: (e) => onchange(Number(e.target.value)) }, attrs));
const ck = (label, checked, onchange, title) => h('label', { class: 'ck', title }, h('input', { type: 'checkbox', checked: !!checked, onchange: (e) => onchange(e.target.checked) }), label);
function seg(value, options, onchange) {
  return h('div', { class: 'seg' }, options.map(([v, t]) => h('button', { class: String(v) === String(value) ? 'on' : '', onclick: () => onchange(v) }, t)));
}
function colorPick(value, onchange, allowTransparent) {
  const opts = [['black', 'Чёрный'], ['white', 'Белый']];
  if (allowTransparent) opts.unshift(['transparent', 'Прозрачный']);
  const isCustom = !opts.some(([v]) => v === value);
  return h('div', { class: 'inline' },
    sel(isCustom ? 'custom' : value, opts.map(([v, t]) => ({ v, t })).concat([{ v: 'custom', t: 'Свой цвет' }]), (v) => onchange(v === 'custom' ? '#202020' : v)),
    isCustom ? h('input', { type: 'color', value: value, onchange: (e) => onchange(e.target.value) }) : null);
}

// Сброс настроек конвертирования к заводским (папка сохранения не трогается; обрезка по времени остаётся)
// сброс = простой режим для выбранного кодека: кодек и папка остаются, всё остальное — как у исходника, самое быстрое кодирование
function freshSettings(old, extra) {
  const keep = {}; if (old) for (const k of ['codec', 'variant', 'container']) if (old[k] != null) keep[k] = old[k];
  const n = fixSettings(Object.assign(clone(CAT.DEFAULT_SETTINGS), keep, extra || {}));
  if (old && old.output) n.output = clone(old.output);
  return n;
}
function resetBtn(onReset, many) {
  return h('button', { class: 'btn sm ghost resetbtn', title: 'Вернуть простой режим: всё как у исходника (размер, частота, звук), кодек остаётся, кодирование самое быстрое', onclick: () => {
    if (!many) { onReset(false); toast('Настройки сброшены', 'ok'); return; }
    modal((box, close) => {
      box.append(h('h2', {}, 'Сбросить настройки конвертирования?'),
        h('p', {}, 'Кодек, формат, качество, размер, обрезка кадра, частота, скорость и звук вернутся к заводским. Папка сохранения и обрезка по времени останутся.'),
        h('div', { style: { display: 'flex', gap: '8px', justifyContent: 'flex-end', marginTop: '12px' } },
          h('button', { class: 'btn ghost', onclick: close }, 'Отмена'),
          h('button', { class: 'btn', onclick: () => { close(); onReset(true); toast('Настройки всех файлов сброшены', 'ok'); } }, 'У всех файлов'),
          h('button', { class: 'btn primary', onclick: () => { close(); onReset(false); toast('Настройки сброшены', 'ok'); } }, 'Только у этого')));
    });
  } }, '↺ Сбросить настройки');
}
function renderSettings() {
  setTimeout(cropLayout, 0);
  const body = $('settingsBody');
  const scroll = body.scrollTop;
  body.replaceChildren();
  if (S.mode === 'convert') {
    const it = S.convert.items.find((x) => x.id === S.convert.sel);
    body.append(h('div', { class: 'title-main' }, 'Настройки конвертации'));
    if (!it) { body.append(h('div', { class: 'subtitle' }, 'Добавьте файлы слева или перетащите их в окно')); return; }
    const marked = S.convert.items.filter((x) => x.checked !== false && !x.error);
    const groupable = marked.length > 1 && it.checked !== false;
    const group = groupable && S.convert.group;
    // общий режим: любое изменение — и все отмеченные файлы получают настройки этого файла (имя файла и обрезка по времени у каждого свои)
    const ch = () => {
      store.set('lastSettings', it.settings);
      if (group) for (const x of marked) if (x !== it) { x.settings = clone(it.settings); if (x.info && x.info.isImage) stillInfo(x, 10); refreshItem(x); }
      renderSettings(); refreshItem(it);
    };
    const reset = (all) => {
      for (const x of all ? S.convert.items : [it]) x.settings = freshSettings(x.settings);
      store.set('lastSettings', freshSettings(it.settings)); renderList(); renderSettings(); cropLayout();
    };
    body.append(h('div', { class: 'title-row' }, h('div', { class: 'subtitle' }, group ? `Отмечено файлов: ${marked.length}` : baseName(it.path)), resetBtn(reset, S.convert.items.length > 1)));
    body.append(isSimple(it.settings)
      ? h('div', { class: 'simplemode on' }, h('b', {}, 'Простой режим'), h('span', {}, ' — всё как у исходника, меняется только кодек; кодирование самое быстрое. Остальное настройте ниже, если нужно.'))
      : h('div', { class: 'simplemode' }, h('span', {}, 'Свои настройки'), h('button', { class: 'btn sm ghost', onclick: () => { it.settings = freshSettings(it.settings); if (group) for (const x of marked) if (x !== it) x.settings = clone(it.settings); store.set('lastSettings', it.settings); renderList(); renderSettings(); cropLayout(); } }, 'Вернуть «как у исходника»')));
    if (groupable) {
      const b = (on, t) => h('button', { class: S.convert.group === on ? 'on' : '', onclick: () => { S.convert.group = on; renderSettings(); } }, t);
      body.append(h('div', { class: 'grpbox' + (group ? ' on' : '') },
        h('div', { class: 'seg' }, b(false, 'Только этот файл'), b(true, `Все отмеченные · ${marked.length}`)),
        group ? h('div', { class: 'hint' }, 'Изменения сразу применяются ко всем отмеченным файлам — они получают настройки этого файла. Имя и обрезка по времени у каждого свои.') : null));
    }
    body.append(...codecSections(it.settings, ch, { size: true, frame: true, audio: true, info: it.info, item: it }));
    body.append(outputSection(it.settings, it, ch));
    body.append(h('div', { class: 'row2', style: { marginTop: '12px' } },
      h('button', { class: 'btn ghost', title: 'Скопировать настройки этого файла всем отмеченным (если ничего не отмечено — всем)', onclick: () => { const to = marked.length ? marked : S.convert.items; for (const x of to) if (x !== it) { x.settings = clone(it.settings); if (x.info && x.info.isImage) stillInfo(x, 10); } renderList(); toast(`Настройки применены: ${to.length} ${to.length === 1 ? 'файл' : 'файлов'}`); } }, 'Применить к отмеченным'),
      h('button', { class: 'btn ghost', onclick: () => reset(false) }, 'Сбросить')));
  } else if (S.mode === 'slides') {
    const st = S.slides;
    if (!st.settings) st.settings = fixSettings(Object.assign(defaultSettings(), { codec: 'h264', variant: 'high' }));
    const ch = () => { renderSettings(); renderFoot(); V.refreshImage(); };
    body.append(h('div', { class: 'title-main' }, 'Видео из картинок'), h('div', { class: 'title-row end' }, resetBtn(() => { st.settings = freshSettings(st.settings, { codec: 'h264', variant: 'high' }); ch(); })), ...slideSection(st.cfg, ch));
    body.append(...codecSections(st.settings, ch, { size: false, frame: false, audio: false }));
    body.append(outputSection(st.settings, st, ch));
  } else if (S.mode === 'merge') {
    const st = S.merge;
    if (!st.settings) st.settings = fixSettings(defaultSettings());
    const ch = () => { renderSettings(); renderFoot(); };
    body.append(h('div', { class: 'title-main' }, 'Склейка роликов в один'), h('div', { class: 'subtitle' }, 'Порядок — перетаскиванием в списке. Каждый ролик можно обрезать на таймлайне.'), h('div', { class: 'title-row end' }, resetBtn(() => { st.settings = freshSettings(st.settings); ch(); })), mergeSection(st.cfg, ch));
    body.append(...codecSections(st.settings, ch, { size: false, frame: false, audio: true, fades: true }));
    body.append(outputSection(st.settings, st, ch));
  }
  body.scrollTop = scroll;
}
function refreshItem(it) {
  const st = S.convert;
  const i = st.items.indexOf(it);
  const old = $('listBody').children[i];
  if (old) old.replaceWith(itemEl(it, i));
}

function presetRow(s, onChange) {
  const opts = [{ v: '', t: '— выбрать пресет —' }, { group: 'Встроенные', items: CAT.PRESETS.map((p, i) => ({ v: 'b' + i, t: p.name })) }];
  if (USER_PRESETS.length) opts.push({ group: 'Мои пресеты', items: USER_PRESETS.map((p, i) => ({ v: 'u' + i, t: p.name })) });
  const apply = (v) => {
    if (!v) return;
    const p = v[0] === 'b' ? CAT.PRESETS[+v.slice(1)] : USER_PRESETS[+v.slice(1)];
    const base = clone(CAT.DEFAULT_SETTINGS);
    const keepOut = clone(s.output || {});
    for (const k of Object.keys(s)) delete s[k];
    Object.assign(s, base, clone(p.s));
    if (p.s.size) s.size = Object.assign(clone(base.size), p.s.size);
    if (p.s.audio) s.audio = Object.assign(clone(base.audio), p.s.audio);
    s.output = keepOut;
    fixSettings(s); onChange();
  };
  return h('div', { class: 'f' }, h('label', {}, 'Пресеты'), h('div', { class: 'inline' }, sel('', opts, apply),
    h('button', { class: 'iconbtn', title: 'Сохранить текущие настройки как пресет', onclick: async () => {
      const name = await ask('Название пресета', settingsLabel(s));
      if (!name) return;
      const copy = clone(s); delete copy.output;
      USER_PRESETS = USER_PRESETS.filter((p) => p.name !== name).concat([{ name, s: copy }]);
      await api.savePresets(USER_PRESETS); onChange(); toast('Пресет сохранён: ' + name, 'ok');
    } }, '💾'),
    USER_PRESETS.length ? h('button', { class: 'iconbtn', title: 'Удалить свой пресет…', onclick: () => modal((box, close) => {
      box.append(h('h2', {}, 'Мои пресеты'), ...USER_PRESETS.map((p, i) => h('div', { class: 'inline', style: { justifyContent: 'space-between', padding: '4px 0' } }, p.name,
        h('button', { class: 'btn sm danger', onclick: async () => { USER_PRESETS.splice(i, 1); await api.savePresets(USER_PRESETS); close(); onChange(); } }, 'Удалить'))));
    }) }, '🗑') : null));
}

function codecSections(s, onChange, o) {
  const out = [];
  const c = codecById(s.codec);
  const v = c.variants.find((x) => x.id === s.variant) || c.variants[0];
  // ── Видео
  const groups = [];
  for (const cd of CAT.CODECS) {
    if (cd.id !== s.codec && !cd.variants.some((x) => variantShown(cd, x))) continue;
    let g = groups.find((x) => x.group === cd.group);
    if (!g) { g = { group: cd.group, items: [] }; groups.push(g); }
    g.items.push({ v: cd.id, t: cd.name + (codecOk(cd) ? '' : ' — нет в ffmpeg') });
  }
  const vid = [presetRow(s, onChange)];
  vid.push(field('Кодек', sel(s.codec, groups, (val) => { s.codec = val; s.variant = null; fixSettings(s); onChange(); })));
  const why = variantWhy(v);
  vid.push(field('Формат', sel(s.variant, c.variants.filter((x) => x.id === s.variant || variantShown(c, x)).map((x) => ({ v: x.id, t: x.name + (variantOk(x) ? '' : ' (недоступно)') })), (val) => { s.variant = val; onChange(); }), null, why || null));
  if (c.containers.length > 1 && !v.onlyMov) vid.push(field('Контейнер (тип файла)', seg(s.container, c.containers.map((x) => [x, '.' + x]), (val) => { s.container = val; onChange(); })));
  if (c.quality) {
    vid.push(field('Качество', sel(s.quality, CAT.QUALITY_LEVELS.map((q) => ({ v: q.id, t: q.name })), (val) => { s.quality = val; onChange(); })));
    if (s.quality === 'crf') {
      const rng = { x264: [0, 51], x265: [0, 51], vp9: [0, 63], av1: [0, 63] }[c.quality];
      vid.push(field(`CRF: ${s.crf} (меньше — лучше качество, больше файл)`, h('input', { type: 'range', min: rng[0], max: rng[1], value: s.crf, oninput: (e) => { e.target.previousSibling.textContent = `CRF: ${e.target.value} (меньше — лучше качество, больше файл)`; }, onchange: (e) => { s.crf = Number(e.target.value); onChange(); } })));
    }
    if (s.quality === 'bitrate') {
      vid.push(h('div', { class: 'row2' },
        field('Битрейт, Мбит/с', numIn(s.bitrate, (n) => { s.bitrate = n; onChange(); }, { min: 0.2, step: 0.5 })),
        c.id === 'h264' ? field('Режим', sel(s.bitrateMode || 'vbr', [{ v: 'vbr', t: 'Переменный (VBR)' }, { v: 'cbr', t: 'Постоянный (CBR)' }], (val) => { s.bitrateMode = val; onChange(); })) : h('div')));
    }
    const hwEnc = c.hw && CAPS.hw[c.hw];
    if (c.hw) vid.push(field('Чем кодировать', encSwitch(s, c, v, onChange)), gpuBox(s, o, c, v));
    if (c.speed && !(s.hw && hwEnc)) vid.push(field('Скорость кодирования', sel(s.speed, CAT.SPEEDS.map((x) => ({ v: x.id, t: x.name })), (val) => { s.speed = val; onChange(); })));
  }
  if (c.chunks) vid.push(field('Чанки HAP (для быстрого чтения 4K)', sel(String(s.chunks), [{ v: 'auto', t: 'Авто' }, ...[1, 2, 4, 8, 16].map((n) => ({ v: String(n), t: String(n) }))], (val) => { s.chunks = val; onChange(); })));
  if (v.alpha && variantOk(v)) vid.push(h('div', { class: 'hint', style: { marginBottom: '6px' } }, 'Прозрачность исходника сохранится. Если у исходника нет альфы — поля при вписывании станут прозрачными.'));
  out.push(sec('video', 'Видео', ...vid));

  // ── Размер
  if (o.size) {
    const z = s.size;
    const sz = [];
    sz.push(field('Size', sel(z.mode, [{ v: 'source', t: 'Как в исходнике' }, { v: 'preset', t: 'Стандартный размер' }, { v: 'custom', t: 'Свой размер' }, { v: 'percent', t: 'В процентах' }], (val) => { z.mode = val; onChange(); })));
    if (z.mode === 'preset') sz.push(field(null, sel(z.preset, CAT.SIZE_PRESETS.map((p) => ({ v: p.id, t: p.name })), (val) => { z.preset = val; onChange(); })));
    if (z.mode === 'custom') {
      const ar = o.info && o.info.width ? o.info.width / o.info.height : 16 / 9;
      sz.push(h('div', { class: 'row2' },
        field('Ширина', numIn(z.w, (n) => { z.w = n; if (z.lock) z.h = Math.round(n / ar / 2) * 2; onChange(); }, { min: 2 })),
        field('Высота', numIn(z.h, (n) => { z.h = n; if (z.lock) z.w = Math.round(n * ar / 2) * 2; onChange(); }, { min: 0, placeholder: 'авто' }))));
      sz.push(ck('Сохранять пропорции исходника', z.lock, (b) => { z.lock = b; if (b) z.h = Math.round(z.w / ar / 2) * 2; onChange(); }));
    }
    if (z.mode === 'percent') sz.push(field(`Масштаб: ${z.percent}%`, h('input', { type: 'range', min: 5, max: 400, step: 5, value: z.percent, oninput: (e) => { e.target.previousSibling.textContent = `Масштаб: ${e.target.value}%`; }, onchange: (e) => { z.percent = Number(e.target.value); onChange(); } })));
    if (z.mode === 'preset' || z.mode === 'custom') {
      sz.push(field('Вписывание', seg(z.fit, [['fit', 'Вписать (поля)'], ['fill', 'Заполнить (обрезать)'], ['stretch', 'Растянуть']], (val) => { z.fit = val; onChange(); })));
      if (z.fit !== 'stretch') sz.push(field('Цвет полей', colorPick(z.bg, (val) => { z.bg = val; onChange(); }, v.alpha)));
    }
    if (z.mode !== 'source') sz.push(field('Алгоритм масштабирования', sel(z.scaler, [{ v: 'lanczos', t: 'Lanczos — самый чёткий' }, { v: 'bicubic', t: 'Bicubic — мягкий' }, { v: 'bilinear', t: 'Bilinear — быстрый' }, { v: 'neighbor', t: 'Nearest — пиксели без размытия (LED)' }], (val) => { z.scaler = val; onChange(); })));
    const est = estimateSize(s, o.info);
    if (est) sz.push(h('div', { class: 'summary' }, 'На выходе: ', h('b', { id: 'sizeOut' }, `${est.W} × ${est.H}`), est.note ? ' — ' + est.note : ''));
    if (est) { const adv = sizeAdvice(s, est.W, est.H); if (adv.length) sz.push(h('div', { class: 'sizeadv' }, ...adv.map((a) => h('div', { class: 'adv ' + a.lvl, 'data-no-tr': '' }, a.t)), h('a', { href: '#', class: 'advmore', onclick: (e) => { e.preventDefault(); openHelp('limits'); } }, 'Пределы разрешения по кодекам →'))); }
    out.push(sec('size', 'Размер', ...sz));
  }

  // ── Кадр и время
  if (o.frame) {
    const fr = [];
    // картинка: сколько секунд длится клип
    if (o.item && o.info && o.info.isImage) fr.push(field('Длительность клипа, с', numIn(s.stillDur || 10, (v) => { s.stillDur = v; stillInfo(o.item); V.drawTimeline && V.drawTimeline(); onChange(); }, { min: 0.04, max: 3600, step: 0.5 }), 'Картинка станет неподвижным видео этой длины. Прозрачность PNG сохранится в кодеке с альфой.'));
    fr.push(h('div', { class: 'row2' },
      field('Частота кадров', sel(String(s.fps), CAT.FPS_LIST.map((f) => ({ v: String(f), t: f === 'source' ? 'Как в исходнике' : f + ' к/с' })), (val) => { s.fps = val === 'source' ? 'source' : Number(val); onChange(); })),
      field('Скорость', sel(String(s.playSpeed), [0.1, 0.2, 0.25, 0.33, 0.5, 0.75, 1, 1.25, 1.5, 2, 3, 4, 8].map((x) => ({ v: String(x), t: x === 1 ? 'Обычная ×1' : (x < 1 ? 'Замедление ×' : 'Ускорение ×') + x })), (val) => { s.playSpeed = Number(val); onChange(); }))));
    if (Number(s.playSpeed) !== 1) {
      const slow = Number(s.playSpeed) < 1;
      const opts = slow ? [
        { v: 'auto', t: 'Авто — дорисовка кадров' },
        { v: 'mci', t: 'Дорисовка кадров (плавный слоу-мо)' },
        { v: 'blend', t: 'Смешивание кадров' },
        { v: 'simple', t: 'Повтор кадров (рывками)' },
      ] : [
        { v: 'auto', t: 'Авто — размытие движения' },
        { v: 'blur', t: 'Размытие движения (motion blur)' },
        { v: 'blend', t: 'Смешивание кадров' },
        { v: 'simple', t: 'Пропуск кадров' },
      ];
      let m = s.speedMode || 'auto';
      if (!opts.some((x) => x.v === m)) m = 'auto';
      const eff = m === 'auto' ? (slow ? 'mci' : 'blur') : m;
      const hints = {
        mci: 'Программа рассчитывает движение и дорисовывает недостающие кадры — замедление плавное, без рывков, как Twixtor / «Оптический поток». Считается в разы дольше.',
        blend: 'Соседние кадры плавно перетекают друг в друга. Быстро, мягче повтора.',
        simple: slow ? 'Каждый кадр просто повторяется — видны рывки. Самый быстрый способ.' : 'Лишние кадры выбрасываются. Быстро, движение может дёргаться.',
        blur: 'Пропущенные кадры смешиваются в шлейф, как у камеры с длинной выдержкой — ускорение выглядит естественно.',
      };
      fr.push(field(slow ? 'Как замедлять' : 'Как ускорять', sel(m, opts, (val) => { s.speedMode = val; onChange(); }), hints[eff]));
      if (!(o.info && !o.info.hasAudio)) fr.push(field('Звук при смене скорости', seg(s.speedAudio || 'tempo', [['tempo', 'Сохранять тон'], ['pitch', 'Как плёнка']], (val) => { s.speedAudio = val; onChange(); }),
        (s.speedAudio || 'tempo') === 'pitch' ? (slow ? 'Звук станет ниже и медленнее, как замедленная плёнка.' : 'Звук станет выше, как ускоренная плёнка.') : 'Голос и музыка звучат в своей тональности, меняется только темп.'));
    }
    if (s.fps !== 'source') {
      const src = o.info && o.info.fps ? +(+o.info.fps).toFixed(3) : null;
      const hints = {
        drop: 'Кадры повторяются или выбрасываются. Быстро, но движение плавнее не станет.',
        blend: 'Соседние кадры плавно смешиваются — мягче, чем повтор, почти так же быстро.',
        mci: 'Полный перерендер: программа рассчитывает движение и рисует новые промежуточные кадры (как Twixtor / «Оптический поток»). Плавно, но в разы дольше.',
        conform: `Все кадры остаются, меняется скорость: ${src || 'исходные'} → ${s.fps} к/с${src ? ` — ролик станет ${s.fps > src ? 'короче' : 'длиннее'} в ${(Math.max(s.fps, src) / Math.min(s.fps, src)).toFixed(3)} раза` : ''}, звук подстроится. Для кино: 25 ↔ 24.`,
      };
      fr.push(field('Как менять частоту кадров', sel(s.fpsMode || 'drop', [
        { v: 'drop', t: 'Повтор / пропуск кадров (быстро)' },
        { v: 'blend', t: 'Смешивание кадров' },
        { v: 'mci', t: 'Интерполяция движения — новые кадры' },
        { v: 'conform', t: 'Конформ — все кадры, меняется скорость' },
      ], (val) => { s.fpsMode = val; onChange(); }), hints[s.fpsMode || 'drop']));
    }
    fr.push(field('Поворот', seg(s.rotate, [[0, '0°'], [90, '90° ↻'], [180, '180°'], [270, '90° ↺']], (val) => { s.rotate = val; onChange(); })));
    fr.push(h('div', { class: 'inline' }, ck('Отразить ⇋', s.flipH, (b) => { s.flipH = b; onChange(); }), ck('Отразить ⇵', s.flipV, (b) => { s.flipV = b; onChange(); }), ck('Реверс ⏪', s.reverse, (b) => { s.reverse = b; onChange(); }, 'Проиграть задом наперёд')));
    const hasCrop = () => !!(s.crop.l || s.crop.t || s.crop.r || s.crop.b);
    fr.push(h('div', { class: 'inline', style: { marginTop: '8px', gap: '8px' } },
      h('button', { class: 'scissors' + (s.cropOn ? ' on' : ''), title: s.cropOn ? 'Обрезка включена — нажмите, чтобы выключить (C)' : 'Включить обрезку кадра: числами или мышкой рамкой на кадре (C)', onclick: () => toggleCrop() }, '✂'),
      h('label', { class: 'lbl', style: { margin: 0, flex: 1 } }, 'Обрезка кадра, px'),
      s.cropOn && hasCrop() ? h('button', { class: 'btn sm ghost', title: 'Убрать обрезку', onclick: () => { Object.assign(s.crop, { l: 0, t: 0, r: 0, b: 0 }); onChange(); } }, 'Сбросить') : null));
    const cin = (k, label) => h('label', { class: 'cx-f cx-' + k }, h('span', {}, label),
      h('input', { type: 'number', value: s.crop[k], min: 0, step: 2, 'data-k': k, disabled: !s.cropOn,
        oninput: (e) => { s.crop[k] = Math.max(0, Math.round(Number(e.target.value) || 0)); updCropCalc(); cropLayout(); },
        onchange: () => onChange() }));
    const cropBlk = h('div', { class: 'crop-block' + (s.cropOn ? '' : ' off'), title: s.cropOn ? null : 'Обрезка выключена — нажмите ✂, чтобы включить' });
    fr.push(cropBlk);
    cropBlk.append(h('div', { class: 'cross' },
      cin('t', 'Сверху'), cin('l', 'Слева'),
      h('div', { class: 'cx-frame', id: 'cxFrame' }, h('div', { class: 'cx-in', id: 'cxIn' }, h('b', { id: 'cxSize' }))),
      cin('r', 'Справа'), cin('b', 'Снизу')));
    cropBlk.append(field('После обрезки', seg(s.cropFit || 'keep', [['keep', 'Новый размер'], ['source', 'Растянуть до исходного']], (v) => { s.cropFit = v; onChange(); })));
    cropBlk.append(h('div', { class: 'summary', id: 'cropCalc' }));
    setTimeout(updCropCalc, 0);
    fr.push(h('div', { class: 'row2', style: { marginTop: '10px' } },
      field('Появление из чёрного, с', numIn(s.fadeIn, (n) => { s.fadeIn = Math.max(0, n); onChange(); }, { min: 0, step: 0.25 })),
      field('Уход в чёрный, с', numIn(s.fadeOut, (n) => { s.fadeOut = Math.max(0, n); onChange(); }, { min: 0, step: 0.25 }))));
    out.push(sec('frame', 'Кадр и время', ...fr));
  } else if (o.fades) {
    out.push(sec('frame', 'Начало и конец', h('div', { class: 'row2' },
      field('Появление, с', numIn(s.fadeIn, (n) => { s.fadeIn = Math.max(0, n); onChange(); }, { min: 0, step: 0.25 })),
      field('Уход, с', numIn(s.fadeOut, (n) => { s.fadeOut = Math.max(0, n); onChange(); }, { min: 0, step: 0.25 })))));
  }

  // ── Звук
  if (o.audio && c.audio) {
    const a = s.audio;
    const au = [ck('Audio', a.enabled, (b) => { a.enabled = b; onChange(); })];
    if (o.info && !o.info.hasAudio) au.push(h('div', { class: 'hint' }, 'В этом файле звука нет.'));
    if (a.enabled) {
      const kind = c.audio === 'pcm' && outExt(s) === 'mov' ? 'pcm' : c.audio === 'opus' ? 'opus' : 'aac';
      au.push(h('div', { class: 'row2' },
        field('Sample Rate', sel(String(a.sampleRate), [{ v: 'source', t: 'Same as Source' }, { v: '44100', t: '44.1 кГц' }, { v: '48000', t: '48 кГц' }, { v: '96000', t: '96 кГц' }], (val) => { a.sampleRate = val === 'source' ? 'source' : Number(val); onChange(); })),
        kind === 'pcm' ? field('Bit Depth', sel(String(a.bitDepth), [{ v: '16', t: '16 бит' }, { v: '24', t: '24 бит' }], (val) => { a.bitDepth = Number(val); onChange(); }))
          : field('Битрейт звука', sel(String(a.bitrate), [128, 192, 256, 320].map((b) => ({ v: String(b), t: b + ' кбит/с' })), (val) => { a.bitrate = Number(val); onChange(); }))));
      au.push(h('div', { class: 'row2' },
        field('Каналы', sel(String(a.channels), [{ v: 'source', t: 'Как в исходнике' }, { v: '2', t: 'Стерео' }, { v: '1', t: 'Моно' }], (val) => { a.channels = val === 'source' ? 'source' : Number(val); onChange(); })),
        field('Громкость, дБ', numIn(a.volume, (n) => { a.volume = n; onChange(); }, { step: 1, min: -40, max: 20 }))));
      au.push(h('div', { class: 'hint' }, kind === 'pcm' ? 'Звук без сжатия (PCM) — как в Alley.' : kind === 'opus' ? 'Звук Opus (для WebM).' : 'Звук AAC.'));
    }
    out.push(sec('audio', 'Звук', ...au));
  }
  return out;
}
function updCropCalc() {
  const box = document.getElementById('cropCalc');
  const it = S.mode === 'convert' ? S.convert.items.find((x) => x.id === S.convert.sel) : null;
  if (!box || !it || !it.info || !it.info.width) { if (box) box.textContent = ''; return; }
  const s = it.settings, c = s.cropOn ? s.crop : { l: 0, t: 0, r: 0, b: 0 };
  let sw = it.info.width, sh = it.info.height;
  if (Math.abs(it.info.rotation || 0) % 180 === 90) [sw, sh] = [sh, sw];
  const cw = Math.max(0, sw - c.l - c.r), ch = Math.max(0, sh - c.t - c.b);
  const est = estimateSize(s, it.info);
  const parts = [h('span', {}, 'Исходник ', h('b', {}, `${sw} × ${sh}`))];
  if (c.l || c.t || c.r || c.b) parts.push(' → после обрезки ', h('b', {}, `${cw} × ${ch}`));
  if (est) parts.push(' → на выходе ', h('b', {}, `${est.W} × ${est.H}`));
  const notes = [];
  if (cw < 16 || ch < 16) notes.push('обрезано слишком много');
  if ((c.l || c.t || c.r || c.b) && s.cropFit === 'source') {
    if (s.size.mode !== 'source') notes.push('размер задан в разделе «Размер» — растягивание до исходного не применяется');
    else if (cw && ch && Math.abs(cw / ch - sw / sh) > 0.01) notes.push('пропорции картинки изменятся (растяжение)');
  }
  const fr = document.getElementById('cxFrame'), inn = document.getElementById('cxIn');
  if (fr && inn) {
    const FW = 120, FH = Math.round(FW * sh / sw);
    fr.style.width = FW + 'px'; fr.style.height = Math.min(90, FH) + 'px';
    const kx = 100 / sw, ky = 100 / sh;
    Object.assign(inn.style, { left: c.l * kx + '%', top: c.t * ky + '%', right: c.r * kx + '%', bottom: c.b * ky + '%' });
    document.getElementById('cxSize').textContent = `${cw}×${ch}`;
  }
  box.replaceChildren(...parts, notes.length ? h('div', { class: 'warn', style: { color: 'var(--amber)', marginTop: '4px' } }, notes.join('; ')) : '');
  const outEl = document.getElementById('sizeOut');
  if (outEl && est) outEl.textContent = `${est.W} × ${est.H}`;
}
function estimateSize(s, info) {
  if (!info || !info.width) return null;
  let w = info.width, hh = info.height;
  if (Math.abs(info.rotation || 0) % 180 === 90) [w, hh] = [hh, w];
  const cc = s.cropOn ? s.crop : { l: 0, t: 0, r: 0, b: 0 };
  w -= (cc.l || 0) + (cc.r || 0); hh -= (cc.t || 0) + (cc.b || 0);
  if (s.rotate === 90 || s.rotate === 270) [w, hh] = [hh, w];
  const z = s.size; let W = w, H = hh;
  const cropped = cc.l || cc.t || cc.r || cc.b;
  if (s.cropFit === 'source' && cropped && z.mode === 'source') {
    W = info.width; H = info.height;
    if (Math.abs(info.rotation || 0) % 180 === 90) [W, H] = [H, W];
    if (s.rotate === 90 || s.rotate === 270) [W, H] = [H, W];
  } else if (z.mode === 'percent') { W = Math.round(w * z.percent / 100); H = Math.round(hh * z.percent / 100); }
  else if (z.mode === 'preset') [W, H] = z.preset.split('x').map(Number);
  else if (z.mode === 'custom') { W = z.w || Math.round(z.h * w / hh); H = z.h || Math.round(z.w * hh / w); }
  const cd = codecById(s.codec), m = cd.align || 1, vr = cd.variants.find((x) => x.id === s.variant) || {}, mh = vr.alignH || m;
  const AW = Math.ceil(W / m) * m, AH = Math.ceil(H / mh) * mh;
  return { W: AW, H: AH, note: AW !== W || AH !== H ? `подогнано до кратности ${m}` : '' };
}
function outputSection(s, owner, onChange) {
  const o = s.output || (s.output = { folder: 'source' });
  const folderOpts = [{ v: 'source', t: S.mode === 'convert' ? 'Рядом с исходником' : 'Рядом с первым файлом' }];
  if (o.folder && o.folder !== 'source') folderOpts.push({ v: o.folder, t: o.folder });
  folderOpts.push({ v: '__pick', t: 'Выбрать папку…' });
  const ext = outExt(s);
  return sec('output', 'Сохранение',
    field('Output Folder', sel(o.folder || 'source', folderOpts, async (v) => {
      if (v === '__pick') { const f = await api.chooseFolder(T('Куда сохранять')); if (f) o.folder = f; } else o.folder = v;
      store.set('lastSettings', Object.assign(store.get('lastSettings', {}), { output: o }));
      onChange();
    })),
    field('Filename', h('div', { class: 'inline' }, h('input', { type: 'text', value: owner.outName || '', onchange: (e) => { owner.outName = e.target.value.trim() || 'video'; onChange(); } }), h('span', { class: 'dim' }, ext === 'png' ? '_00000.png' : '.' + ext)),
      ext === 'png' ? 'Кадры будут сохранены в отдельную папку.' : 'Если такой файл уже есть — к имени добавится номер, старый файл не перезапишется.'));
}

function slideSection(cfg, onChange) {
  const k = [];
  k.push(field('Режим', seg(cfg.mode, [['slides', 'Слайдшоу'], ['sequence', 'Секвенция кадров']], (v) => { cfg.mode = v; onChange(); renderList(); }),
    cfg.mode === 'sequence' ? 'Каждая картинка = один кадр (кадры из After Effects, Blender, Cinema 4D).' : 'Каждая картинка показывается заданное время.'));
  k.push(h('div', { class: 'row2' },
    cfg.mode === 'slides' ? field('Длительность картинки, с', numIn(cfg.duration, (n) => { cfg.duration = Math.max(0.04, n); onChange(); renderList(); }, { min: 0.04, step: 0.5 })) : h('div'),
    field('Частота кадров', sel(String(cfg.fps), [12, 15, 23.976, 24, 25, 29.97, 30, 50, 59.94, 60].map((f) => ({ v: String(f), t: f + ' к/с' })), (v) => { cfg.fps = Number(v); onChange(); }))));
  if (cfg.mode === 'slides') {
    const tr = cfg.transition;
    k.push(h('div', { class: 'f' }, h('label', {}, 'Переход (Transition)'), seg(tr.enabled ? 'on' : 'off', [['on', 'ВКЛ'], ['off', 'ВЫКЛ']], (v) => { tr.enabled = v === 'on'; onChange(); })));
    if (tr.enabled) {
      k.push(h('div', { class: 'row2' },
        field('Тип', sel(tr.type, CAT.TRANSITIONS.map(([v, t]) => ({ v, t })), (v) => { tr.type = v; onChange(); })),
        field('Длительность, с', numIn(tr.duration, (n) => { tr.duration = clamp(n, 0.04, 30); onChange(); }, { min: 0.04, step: 0.25 }))));
      if (tr.duration * 2 > cfg.duration) k.push(h('div', { class: 'warn' }, 'Переход длиннее половины картинки — он будет укорочен автоматически.'));
    }
  }
  // размер кадра
  const presetId = `${cfg.w}x${cfg.h}`;
  const known = CAT.SIZE_PRESETS.some((p) => p.id === presetId);
  k.push(field('Размер видео', sel(known ? presetId : 'custom', CAT.SIZE_PRESETS.map((p) => ({ v: p.id, t: p.name })).concat([{ v: 'custom', t: 'Свой размер' }]), (v) => { if (v !== 'custom') [cfg.w, cfg.h] = v.split('x').map(Number); else cfg.w = cfg.w + 2; onChange(); })));
  if (!known) k.push(h('div', { class: 'row2' }, field('Ширина', numIn(cfg.w, (n) => { cfg.w = Math.max(2, n); onChange(); })), field('Высота', numIn(cfg.h, (n) => { cfg.h = Math.max(2, n); onChange(); }))));
  k.push(field('Вписывание картинок', seg(cfg.fit, [['fit', 'Вписать'], ['fill', 'Заполнить'], ['stretch', 'Растянуть']], (v) => { cfg.fit = v; onChange(); })));
  const sCodec = codecById(S.slides.settings.codec);
  const alphaOut = (sCodec.variants.find((x) => x.id === S.slides.settings.variant) || {}).alpha;
  k.push(field('Фон', colorPick(cfg.bg, (v) => { cfg.bg = v; onChange(); }, true), cfg.bg === 'transparent' && !alphaOut ? null : null, cfg.bg === 'transparent' && !alphaOut ? 'Прозрачный фон сохранится только в формате с альфой (ProRes 4444 + Alpha, HAP Alpha, VP9 Alpha, PNG RGBA…). Сейчас будет чёрный.' : null));
  k.push(field('Масштабирование', sel(cfg.scaler, [{ v: 'lanczos', t: 'Lanczos — чётко' }, { v: 'bicubic', t: 'Bicubic — мягко' }, { v: 'neighbor', t: 'Nearest — пиксель-арт / LED' }], (v) => { cfg.scaler = v; onChange(); })));
  k.push(h('div', { class: 'row2' },
    field('Появление в начале, с', numIn(cfg.fadeIn, (n) => { cfg.fadeIn = Math.max(0, n); onChange(); }, { min: 0, step: 0.5 })),
    field('Уход в конце, с', numIn(cfg.fadeOut, (n) => { cfg.fadeOut = Math.max(0, n); onChange(); }, { min: 0, step: 0.5 }))));
  // музыка
  const a = cfg.audio;
  const mus = [h('div', { class: 'inline' },
    h('button', { class: 'btn sm', onclick: async () => { const p = await api.open('audio'); if (p[0]) { a.path = p[0]; onChange(); } } }, a.path ? 'Заменить' : '+ Добавить музыку'),
    a.path ? h('span', { class: 'dim', style: { overflow: 'hidden', textOverflow: 'ellipsis', whiteSpace: 'nowrap' } }, baseName(a.path)) : h('span', { class: 'dim' }, 'без звука'),
    a.path ? h('button', { class: 'iconbtn sm', onclick: () => { a.path = ''; onChange(); } }, '✕') : null)];
  if (a.path) {
    mus.push(ck('Повторять музыку, если она короче видео', a.loop, (b) => { a.loop = b; onChange(); }));
    mus.push(h('div', { class: 'row3' },
      field('Нарастание, с', numIn(a.fadeIn, (n) => { a.fadeIn = Math.max(0, n); onChange(); }, { min: 0, step: 0.5 })),
      field('Затухание, с', numIn(a.fadeOut, (n) => { a.fadeOut = Math.max(0, n); onChange(); }, { min: 0, step: 0.5 })),
      field('Громкость, дБ', numIn(a.volume, (n) => { a.volume = n; onChange(); }, { step: 1 }))));
  }
  return [sec('slides', 'Картинки и переходы', ...k), sec('music', 'Музыка', ...mus)];
}
function mergeSection(cfg, onChange) {
  const k = [];
  k.push(field('Размер итогового видео', sel(cfg.sizeMode, [{ v: 'first', t: 'Как у первого ролика' }, { v: 'preset', t: 'Стандартный размер' }, { v: 'custom', t: 'Свой размер' }], (v) => { cfg.sizeMode = v; onChange(); })));
  if (cfg.sizeMode === 'preset') k.push(field(null, sel(cfg.preset, CAT.SIZE_PRESETS.map((p) => ({ v: p.id, t: p.name })), (v) => { cfg.preset = v; onChange(); })));
  if (cfg.sizeMode === 'custom') k.push(h('div', { class: 'row2' }, field('Ширина', numIn(cfg.w, (n) => { cfg.w = n; onChange(); })), field('Высота', numIn(cfg.h, (n) => { cfg.h = n; onChange(); }))));
  k.push(field('Частота кадров', sel(String(cfg.fps), [{ v: '0', t: 'Как у первого ролика' }, ...[23.976, 24, 25, 29.97, 30, 50, 59.94, 60].map((f) => ({ v: String(f), t: f + ' к/с' }))], (v) => { cfg.fps = Number(v); onChange(); })));
  k.push(field('Если размеры роликов разные', seg(cfg.fit, [['fit', 'Вписать'], ['fill', 'Заполнить'], ['stretch', 'Растянуть']], (v) => { cfg.fit = v; onChange(); })));
  const mc = codecById(S.merge.settings.codec);
  const alphaOut = (mc.variants.find((x) => x.id === S.merge.settings.variant) || {}).alpha;
  if (cfg.fit === 'fit') k.push(field('Цвет полей', colorPick(cfg.bg, (v) => { cfg.bg = v; onChange(); }, alphaOut)));
  const tr = cfg.transition;
  k.push(h('div', { class: 'f' }, h('label', {}, 'Переход между роликами'), seg(tr.enabled ? 'on' : 'off', [['on', 'ВКЛ'], ['off', 'ВЫКЛ (встык)']], (v) => { tr.enabled = v === 'on'; onChange(); })));
  if (tr.enabled) k.push(h('div', { class: 'row2' },
    field('Тип', sel(tr.type, CAT.TRANSITIONS.map(([v, t]) => ({ v, t })), (v) => { tr.type = v; onChange(); })),
    field('Длительность, с', numIn(tr.duration, (n) => { tr.duration = clamp(n, 0.04, 10); onChange(); }, { min: 0.04, step: 0.25 }))));
  return sec('merge', 'Склейка', ...k);
}
function mergeDims() {
  const cfg = S.merge.cfg;
  if (cfg.sizeMode === 'preset') { const [w, hh] = cfg.preset.split('x').map(Number); return { w, h: hh }; }
  if (cfg.sizeMode === 'custom') return { w: cfg.w, h: cfg.h };
  return { w: 0, h: 0 };
}

// ───────────────────────── просмотр (колонка 3) ─────────────────────────
const img = $('img');
// Видео играет либо встроенный декодер окна (H.264, VP9, AV1 — аппаратно, быстрее всего),
// либо движок VLP на ffmpeg (любые кодеки и контейнеры: HAP, DXV, ProRes, HEVC, MPEG-2, DNxHD…), прямо с диска.
const vEl = $('vid');
const ffCanvas = h('canvas', { id: 'ffc', class: 'ffc', hidden: true });
vEl.after(ffCanvas);
const FP = new FFPlayer(ffCanvas, { server: null, audio: 'play', maxW: 1920 }); // просмотр: не больше 1920 по ширине — 4K не гоняется через процессор зря

const waveData = new Map(); // форма звука: путь → пики (null — считается, false — нет)
// нажали «Плей» — подсчёт волны останавливается (не отнимает диск и процессор у воспроизведения), продолжится на паузе
vEl.addEventListener('play', stopWave); FP.addEventListener('play', stopWave);
function stopWave() {
  if (!api.waveStop) return;
  let any = false; for (const [k, v] of waveData) if (v === null) { waveData.delete(k); any = true; }
  if (any) api.waveStop();
}
// ── индикатор уровня звука L / R (как в Alley): звук плеера идёт ещё и в «ответвление», с которого читаем уровень
// «выключено» = −100 дБ, а не ровный ноль: при полной тишине Chromium усыпляет вывод звука и часы плеера идут рывками.
// −100 дБ ниже младшего бита 16-битного звука — в зале это тишина.
const OFF = 1e-5;
const VU = (() => {
  let ctx = null, split = null, an = [], native = false, master = null;
  const lv = [0, 0], peak = [0, 0], peakT = [0, 0], buf = new Float32Array(512);
  function init() {
    if (ctx) return ctx;
    try {
      ctx = new (window.AudioContext || window.webkitAudioContext)({ sampleRate: 48000 });
      split = ctx.createChannelSplitter(2);
      // моно-звук раскладываем на оба канала
      const up = ctx.createGain(); up.channelCount = 2; up.channelCountMode = 'explicit'; up.channelInterpretation = 'speakers'; up.connect(split);
      split._in = up;
      an = [0, 1].map((i) => { const a = ctx.createAnalyser(); a.fftSize = 512; split.connect(a, i); return a; });
      // общий выключатель звука: всё, что играет программа, идёт в колонки через master (уровень показываем и при выключенном звуке)
      master = ctx.createGain(); master.gain.value = S.sound ? 1 : OFF; master.connect(ctx.destination);
      FP.opt.actx = ctx; FP.opt.audioNode = master; FP.opt.tap = (actx) => (actx === ctx ? split._in : null);
    } catch { ctx = null; }
    return ctx;
  }
  function hookNative() {
    if (native || !init()) return;
    try { const src = ctx.createMediaElementSource(vEl); src.connect(master); src.connect(split._in); native = true; } catch { /* */ }
  }
  vEl.addEventListener('play', () => { hookNative(); if (ctx && ctx.state === 'suspended') ctx.resume().catch(() => {}); });
  init();
  const cv = $('vu'), g = cv.getContext('2d');
  let last = '';
  function draw(noAudio) {
    const W = cv.width, H = cv.height, n = 15, bw = 10, gap = 6;
    const key = noAudio ? 'na' : lv.map((x) => Math.round(x * 30)).join() + peak.map((x) => Math.round(x * 30)).join();
    if (key === last) return; last = key;
    g.clearRect(0, 0, W, H);
    for (let c = 0; c < 2; c++) {
      const x = c * (bw + gap);
      for (let j = 0; j < n; j++) {
        const y = H - (j + 1) * (H / n) + 0.5, on = !noAudio && j < Math.round(lv[c] * n), pk = !noAudio && j === Math.round(peak[c] * n) - 1;
        const col = j >= 12 ? '#ff4d5e' : j >= 9 ? '#ffd23f' : '#3ddc84';
        g.globalAlpha = on || pk ? 1 : 0.13; g.fillStyle = noAudio ? '#6b7d80' : col;
        g.fillRect(x, y, bw, H / n - 1.2);
      }
    }
    g.globalAlpha = 1;
  }
  function tick() {
    const it = V.item, noAudio = !it || V.kind !== 'video' || !(it.info && it.info.hasAudio !== false) || (it.info && it.info.isImage);
    cv.title = T(noAudio ? 'Нет звуковой дорожки' : 'Уровень звука L / R');
    const now = performance.now();
    for (let c = 0; c < 2; c++) {
      let p = 0;
      if (ctx && an[c] && !vid.paused && !noAudio) { an[c].getFloatTimeDomainData(buf); for (let i = 0; i < buf.length; i++) { const v = Math.abs(buf[i]); if (v > p) p = v; } }
      // шкала в децибелах: −48 дБ … 0 дБ
      const db = p > 0 ? 20 * Math.log10(p) : -100, x = clamp((db + 48) / 48, 0, 1);
      lv[c] = x > lv[c] ? x : lv[c] * 0.88; // быстро вверх, плавно вниз
      if (lv[c] >= peak[c] || now - peakT[c] > 1200) { peak[c] = lv[c]; peakT[c] = now; }
    }
    draw(noAudio);
  }
  return { tick, get master() { return master; }, sound(on) { if (master) master.gain.setTargetAtTime(on ? 1 : OFF, ctx.currentTime, 0.015); } };
})();
const NATIVE = { h264: /^yuvj?420p$/, vp8: /./, vp9: /^yuva?420p$/, av1: /^yuv420p$/ };
// H.265 (HEVC): если система умеет декодировать его видеокартой (Windows 10/11, macOS 11+), играет встроенный плеер —
// без копирования кадров, как в VLC. Иначе — движок VLP (тоже с декодированием видеокартой, где можно).
try {
  const t = document.createElement('video');
  const ok8 = /probably|maybe/.test(t.canPlayType('video/mp4; codecs="hvc1.1.6.L153.B0"')) && (!window.MediaSource || MediaSource.isTypeSupported('video/mp4; codecs="hvc1.1.6.L153.B0"'));
  const ok10 = ok8 && /probably|maybe/.test(t.canPlayType('video/mp4; codecs="hvc1.2.4.L153.B0"'));
  if (ok8) NATIVE.hevc = ok10 ? /^yuv420p(10le)?$/ : /^yuv420p$/;
} catch { /* */ }
function canNative(info) {
  if (!info || !info.vcodec) return false;
  const re = NATIVE[info.vcodec];
  return !!re && re.test(info.pix || 'yuv420p') && /\.(mp4|m4v|mov|webm|mkv)$/i.test(info.path || '');
}
const vid = {
  backend: 'native', _rate: 1, _rev: false,
  get m() { return this.backend === 'ff' ? FP : vEl; },
  get el() { return this.backend === 'ff' ? ffCanvas : vEl; },
  get currentTime() { return this.m.currentTime; }, set currentTime(t) { this.m.currentTime = t; },
  get paused() { return this.m.paused; }, get ended() { return this.m.ended; },
  get duration() { return this.m.duration; },
  get videoWidth() { return this.m.videoWidth; }, get videoHeight() { return this.m.videoHeight; },
  get volume() { return vEl.volume; }, set volume(v) { vEl.volume = v; FP.volume = v; },
  // общий выключатель звука работает на выходе звука (VU.master), а не через muted — у беззвучного видео браузер может включать энергосбережение
  get muted() { return !!this._um; }, set muted(m) { this._um = !!m; const e = this._um || (!S.sound && !VU.master); vEl.muted = e; FP.muted = e; },
  get loop() { return vEl.loop; }, set loop(v) { vEl.loop = !!v; FP.loop = !!v; },
  get playbackRate() { return this._rate; },
  set playbackRate(r) { this._rate = r; vEl.playbackRate = r; FP.playbackRate = r; out('rate', { rate: r }); },
  get reverse() { return this._rev; },
  set reverse(b) {
    this._rev = !!b;
    // назад встроенный декодер не умеет — переходим на движок VLP с того же кадра
    if (b && this.backend === 'native' && this.info && this.info.path) { const t = vEl.currentTime, was = !vEl.paused; this.useFF(this.info, t, was); }
    FP.reverse = this._rev; out('reverse', { on: this._rev });
  },
  play() { return this.m.play(); }, pause() { this.m.pause(); },
  getBoundingClientRect() { return this.el.getBoundingClientRect(); },
  set hidden(b) { vEl.hidden = b || this.backend !== 'native'; ffCanvas.hidden = b || this.backend !== 'ff'; },
  // шахматка под прозрачным роликом — только там, где лежит сам кадр (поля по краям остаются чёрными)
  setAlphaBg(on) { this._alphaBg = !!on; placeChecker(); },
  addEventListener(type, fn) {
    vEl.addEventListener(type, (e) => { if (this.backend === 'native') fn(e); });
    FP.addEventListener(type, (e) => { if (this.backend === 'ff') fn(e); });
  },
  // открыть файл с диска (info.path) или временный url (предпросмотр)
  open(info, url) {
    this.info = info || null;
    if (info && info.path && FP.opt.server && !canNative(info)) return this.useFF(info, 0, false);
    FP.destroy(); this.backend = 'native'; this.hidden = false;
    vEl.defaultPlaybackRate = this._rate; vEl.src = url || (info && info.url) || ''; vEl.playbackRate = this._rate;
    if (this._rev && info && info.path && FP.opt.server) this.reverse = true;
  },
  useFF(info, t, play) {
    vEl.pause(); vEl.removeAttribute('src'); vEl.load();
    this.backend = 'ff'; this.hidden = false;
    FP.playbackRate = this._rate; FP.reverse = this._rev;
    FP.load(info);
    if (t) FP.currentTime = t;
    if (play) FP.play();
    out('load', V.outMsg ? V.outMsg() : {});
  },
  close() { vEl.pause(); vEl.removeAttribute('src'); vEl.load(); FP.destroy(); this.info = null; this.backend = 'native'; this.hidden = false; },
};

// что сейчас в просмотре программы — по этому ключу выход сверяет, тот ли ролик он показывает
function outKey() { const info = vid.info || (V.item && V.item.info) || {}; return info.path || (vid.backend === 'native' ? vEl.getAttribute('src') || '' : ''); }
const V = {
  item: null, kind: null, A: null, B: null, raf: 0, lastSync: 0,
  get trim() { return this.item && this.item.trim; },
  get duration() { return (this.item && this.item.info && this.item.info.duration) || vid.duration || 0; },
  get fps() { return (this.item && this.item.info && this.item.info.fps) || 25; },
  clear() {
    this.item = null; this.kind = null; vid.close(); img.hidden = true; img.removeAttribute('src'); updEmpty();
    vid.hidden = false; $('vZoom').textContent = ''; $('vNote').textContent = '';
    const fb = document.querySelector('.frame-box'); if (fb) fb.remove();
    this.drawTimeline(); out('clear'); setTimeout(cropLayout, 0);
  },
  async showVideo(it, { autoplay = false, start = null } = {}) {
    const fb = document.querySelector('.frame-box'); if (fb) fb.remove();
    this.item = it; this.kind = 'video'; this.A = this.B = null; updEmpty();
    img.hidden = true; vid.hidden = false;
    $('vTitle').textContent = baseName(it.path);
    $('vNote').textContent = '';
    vid.setAlphaBg(!!(it.info && it.info.alpha));
    this._autoplay = autoplay;
    this._start = start != null ? start : (S.mode === 'player' ? 0 : (it.trim && it.trim.in) || 0);
    vid.loop = wantLoop(); // повтор — до запуска, чтобы и первый круг шёл без остановки
    vid.open(Object.assign({ path: it.path }, it.info), it.info && it.info.url);
    out('load', Object.assign(this.outMsg(autoplay), { advance: !!this._advance })); this._advance = false;
    this.drawTimeline();
  },
  // что отправить на видеовыход и в NDI: файл с диска и как его играть
  outMsg(autoplay) {
    const info = vid.info || (this.item && this.item.info) || {};
    // адрес берём тот, что только что назначен: currentSrc обновляется не сразу и мог отдать ПРЕДЫДУЩИЙ ролик
    const url = vid.backend === 'native' ? vEl.getAttribute('src') || vEl.currentSrc || info.url : '';
    return { engine: vid.backend, url, info: info.path ? Object.assign({}, info) : null, key: outKey(),
      alpha: !!info.alpha, autoplay: autoplay == null ? !vid.paused : autoplay, t: vid.currentTime || 0, rate: vid.playbackRate, reverse: vid.reverse, loop: vid.loop };
  },
  showImage(it) {
    this.item = it; this.kind = 'image'; updEmpty(); setTimeout(cropLayout, 0);
    vid.pause(); vid.hidden = true; img.hidden = true; FP.clear();
    $('vTitle').textContent = baseName(it.path); $('vNote').textContent = '';
    this.refreshImage();
    const ic = it.cfg || S.slides.cfg;
    out('image', { url: it.url, bg: ic.bg, fit: ic.fit, w: ic.w, h: ic.h });
    this.drawTimeline();
  },
  refreshImage() {
    if (this.kind !== 'image' || !this.item) return;
    const cfg = this.item.cfg || S.slides.cfg;
    let fb = document.querySelector('.frame-box');
    if (!fb) { fb = h('div', { class: 'frame-box' }, h('img')); $('stage').append(fb); }
    const stage = $('stage').getBoundingClientRect();
    const k = Math.min((stage.width - 20) / cfg.w, (stage.height - 20) / cfg.h);
    Object.assign(fb.style, { width: cfg.w * k + 'px', height: cfg.h * k + 'px',
      background: cfg.bg === 'transparent' ? 'var(--alpha-checker)' : cfg.bg });
    const im = fb.querySelector('img');
    im.src = this.item.url;
    im.style.objectFit = { fit: 'contain', fill: 'cover', stretch: 'fill' }[cfg.fit];
    im.style.imageRendering = cfg.scaler === 'neighbor' ? 'pixelated' : 'auto';
    $('vZoom').textContent = `— ${cfg.w}×${cfg.h} · Zoom ${Math.round(k * 100)}%`;
  },
  playUrl(url, title) {
    const fb = document.querySelector('.frame-box'); if (fb) fb.remove();
    this.item = { id: 'preview', path: '', info: { url, duration: 0, fps: 25 }, trim: null }; updEmpty();
    this.kind = 'video'; img.hidden = true; vid.setAlphaBg(false);
    $('vTitle').textContent = title; $('vNote').textContent = 'предпросмотр';
    this._autoplay = true; this._start = 0;
    vid.open(null, url);
    out('load', this.outMsg(true));
  },
  toggle() { if (S.mode === 'player' && !S.player.live && S.player.items.length) { playIndex(Math.max(0, S.player.items.findIndex((x) => x.id === S.player.sel))); return; } if (this.kind !== 'video' || (!vid.info && !vEl.currentSrc)) return; if (vid.paused) { if (atTrimEnd()) vid.currentTime = (this.trim && this.trim.in) || 0; vid.play().catch(() => {}); } else vid.pause(); },
  seek(t) { if (this.kind !== 'video') return; vid.currentTime = clamp(t, 0, this.duration || vid.duration || 0); out('seek', { t: vid.currentTime }); this.drawHead(); },
  step(n) { vid.pause(); this.seek(vid.currentTime + n / this.fps); },

  drawTimeline() {
    const track = $('tlTrack');
    track.replaceChildren();
    const D = this.duration;
    const t = this.trim;
    const editable = t && (S.mode === 'convert' || S.mode === 'merge') && this.kind === 'video' && this.item && this.item.id !== 'preview';
    $('tlIn').hidden = $('tlOut').hidden = !editable;
    $('trimTools').style.visibility = editable ? 'visible' : 'hidden';
    if (D && editable) {
      const p = (x) => (100 * x / D) + '%';
      const a = t.in || 0, b = t.out == null ? D : t.out;
      track.append(h('div', { class: 'keep', style: { left: p(a), width: p(b - a) } }));
      if (a > 0) track.append(h('div', { class: 'off', style: { left: 0, width: p(a) } }));
      if (b < D) track.append(h('div', { class: 'off', style: { left: p(b), right: 0 } }));
      for (const c of t.cuts || []) track.append(h('div', { class: 'cut', style: { left: p(c.start), width: p(c.end - c.start) } }));
      $('tlIn').style.left = p(a); $('tlOut').style.left = p(b);
      const ab = $('tlAB');
      if (this.A != null) {
        const s = this.B != null ? Math.min(this.A, this.B) : this.A, e = this.B != null ? Math.max(this.A, this.B) : this.A;
        ab.hidden = false; ab.style.left = p(s); ab.style.width = `max(2px, ${p(e - s)})`;
      } else ab.hidden = true;
    } else { $('tlAB').hidden = true; if (D) track.append(h('div', { class: 'keep', style: { left: 0, right: 0 } })); }
    this.drawWave(track);
    $('tcDur').textContent = '/ ' + fmtTime(D);
    $('bA').classList.toggle('set', this.A != null); $('bB').classList.toggle('set', this.B != null);
    this.drawCuts(editable);
    this.drawHead();
  },
  // форма звука прямо в таймлайне (как в Alley); у роликов без звука таймлайн остаётся тонким
  drawWave(track) {
    const it = this.item, tl = $('timeline');
    const on = this.kind === 'video' && it && it.id !== 'preview' && it.path && it.info && it.info.hasAudio && !it.info.isImage && this.duration > 0;
    tl.classList.toggle('wave', !!on);
    if (!on) return;
    const pk = waveData.get(it.path);
    if (pk === undefined) {
      waveData.set(it.path, null); // считается
      // считаем только на паузе (1,5 с подряд): для подсчёта ffmpeg читает файл целиком, а большие 4K-файлы — это гигабайты с диска
      // ролик сменили, пока ждали, — подсчёт отменяется (посчитаем, когда его откроют снова)
      new Promise((ok, no) => { const t0 = performance.now(); let still = 0; const w = () => { if (this.item !== it) return no(new Error('сменён')); still = vid.paused ? still + 250 : 0; if (still >= 1500) ok(); else setTimeout(w, 250); }; setTimeout(w, 250); }).then(() => (api.wave ? api.wave(it.path, this.duration) : null)).then((p) => { if (p === 'stopped') { if (waveData.get(it.path) === null) waveData.delete(it.path); return; } waveData.set(it.path, p || false); if (this.item === it) this.drawTimeline(); }).catch(() => { if (waveData.get(it.path) === null) waveData.delete(it.path); });
      return;
    }
    if (!pk) return;
    const cv = h('canvas', { class: 'tl-wave' });
    const first = track.querySelector('.off, .cut');
    track.insertBefore(cv, first || null);
    requestAnimationFrame(() => {
      const dpr = window.devicePixelRatio || 1, W = Math.max(1, Math.round(track.clientWidth * dpr)), H = Math.max(1, Math.round(track.clientHeight * dpr));
      cv.width = W; cv.height = H;
      const g = cv.getContext('2d'), n = pk.length, mid = H / 2;
      g.fillStyle = 'rgba(225, 250, 255, .62)';
      for (let x = 0; x < W; x++) {
        const a = Math.floor(x / W * n), b = Math.max(a + 1, Math.floor((x + 1) / W * n));
        let v = 0; for (let i = a; i < b && i < n; i++) if (pk[i] > v) v = pk[i];
        const hh = Math.max(dpr * 0.5, Math.sqrt(v) * (H * 0.46)); // корень — тихие места тоже видно
        g.fillRect(x, mid - hh, 1, hh * 2);
      }
    });
  },
  drawCuts(editable) {
    const box = $('cutsList');
    box.replaceChildren();
    if (!editable) return;
    const t = this.trim; const D = this.duration;
    const tin = (val, set) => h('input', { type: 'text', value: fmtTime(val), onchange: (e) => { const x = parseTime(e.target.value); if (x != null) set(clamp(x, 0, D)); afterTrim(); } });
    box.append(h('span', { class: 'chip ok' }, 'Начало', tin(t.in || 0, (x) => { t.in = Math.min(x, (t.out == null ? D : t.out) - 0.04); }), 'Конец', tin(t.out == null ? D : t.out, (x) => { t.out = Math.max(x, (t.in || 0) + 0.04); }),
      h('span', { class: 'dim' }, '→ ' + fmtTime(keptDuration(this.item)))));
    (t.cuts || []).forEach((c, i) => box.append(h('span', { class: 'chip' }, `✂ ${i + 1}`, tin(c.start, (x) => { c.start = x; }), '–', tin(c.end, (x) => { c.end = x; }),
      h('button', { title: 'Перейти', onclick: () => this.seek(Math.max(0, c.start - 1)) }, '▶'),
      h('button', { title: 'Вернуть этот кусок', onclick: () => { t.cuts.splice(i, 1); afterTrim(); } }, '✕'))));
  },
  drawHead() {
    const D = this.duration;
    const ct = vid.currentTime || 0;
    $('tlHead').style.left = D ? (100 * ct / D) + '%' : '0';
    $('tc').textContent = fmtTime(ct);
    setIcon('bPlay', vid.paused ? 'play' : 'pause');
    if (vid.videoWidth && this.kind === 'video') {
      const r = vid.getBoundingClientRect();
      const sw = (this.item.info && this.item.info.width) || vid.videoWidth, sh = (this.item.info && this.item.info.height) || vid.videoHeight;
      $('vZoom').textContent = `— ${sw}×${sh} · Zoom ${Math.round(100 * Math.min(r.width / sw, r.height / sh))}%`;
    }
  },
};
function atTrimEnd() { const t = V.trim; if (!t || S.mode === 'player') return vid.ended; const b = t.out == null ? V.duration : t.out; return vid.currentTime >= b - 0.05; }
function afterTrim() {
  const it = V.item; if (!it) return;
  V.drawTimeline();
  const st = cur(); const i = st.items.indexOf(it);
  const el = $('listBody').children[i]; if (el) el.replaceWith(itemEl(it, i));
  renderFoot();
}

vid.addEventListener('loadedmetadata', () => {
  setTimeout(cropLayout, 0);
  if (V._start) vid.currentTime = V._start;
  if (V._autoplay) vid.play().catch(() => {});
  V.drawTimeline();
  // встроенный декодер открыл файл, но картинки нет — молча переходим на движок VLP
  if (vid.backend === 'native' && !vEl.videoWidth && vid.info && vid.info.path && vid.info.width && FP.opt.server) vid.useFF(vid.info, V._start || 0, V._autoplay);
});
vEl.addEventListener('error', () => { if (vid.backend === 'native' && vid.info && vid.info.path && FP.opt.server) vid.useFF(vid.info, V._start || 0, V._autoplay); });
FP.addEventListener('error', (e) => { if (vid.backend === 'ff') $('vNote').textContent = 'Не удалось прочитать файл: ' + (e.message || ''); });
vid.addEventListener('play', () => { out('play', { t: vid.currentTime }); V.drawHead(); if (S.mode === 'player') renderFoot(); });
vid.addEventListener('pause', () => { out('pause', { t: vid.currentTime }); V.drawHead(); if (S.mode === 'player') renderFoot(); });
vid.addEventListener('seeked', () => out('seek', { t: vid.currentTime }));
vid.addEventListener('ended', () => { V.drawHead(); if (S.mode === 'player') playerEnded(); else if (S.prevLoop && V.kind === 'video') { vid.currentTime = (V.trim && V.trim.in) || 0; vid.play().catch(() => {}); } });
function tick() {
  VU.tick();
  if (!vid.paused && V.kind === 'video') {
    // при просмотре пропускаем вырезанные куски и останавливаемся на конце — сразу видно, каким будет ролик
    const t = V.trim;
    if (t && (S.mode === 'convert' || S.mode === 'merge')) {
      const ct = vid.currentTime;
      const cutNow = (t.cuts || []).find((c) => ct >= c.start && ct < c.end - 0.02);
      if (cutNow) vid.currentTime = cutNow.end;
      const b = t.out == null ? V.duration : t.out;
      if (ct >= b) { if (S.prevLoop) { vid.currentTime = t.in || 0; } else { vid.pause(); vid.currentTime = b; } }
    }
    V.drawHead();
    const now = performance.now();
    if (now - V.lastSync > 500) { V.lastSync = now; out('sync', { t: vid.currentTime, playing: true, key: outKey() }); }
  }
  requestAnimationFrame(tick);
}
requestAnimationFrame(tick);

// таймлайн: перемотка и ручки
(function timelineMouse() {
  const tl = $('timeline');
  const posToTime = (x) => { const r = $('tlTrack').getBoundingClientRect(); return clamp((x - r.left) / r.width, 0, 1) * V.duration; };
  let drag = null;
  tl.addEventListener('mousedown', (e) => {
    if (!V.duration) return;
    if (e.target === $('tlIn')) drag = 'in'; else if (e.target === $('tlOut')) drag = 'out'; else drag = 'seek';
    move(e);
  });
  const move = (e) => {
    if (!drag) return;
    const t = posToTime(e.clientX), tr = V.trim, D = V.duration;
    if (drag === 'seek') V.seek(t);
    else if (drag === 'in') { tr.in = clamp(t, 0, (tr.out == null ? D : tr.out) - 0.04); V.seek(tr.in); V.drawTimeline(); }
    else { tr.out = clamp(t, (tr.in || 0) + 0.04, D); if (tr.out >= D - 0.001) tr.out = null; V.seek(tr.out == null ? D : tr.out); V.drawTimeline(); }
  };
  window.addEventListener('mousemove', move);
  window.addEventListener('mouseup', () => { if (drag === 'in' || drag === 'out') afterTrim(); drag = null; });
})();

function setIn() { const t = V.trim; if (!t) return; t.in = Math.min(vid.currentTime, (t.out == null ? V.duration : t.out) - 0.04); afterTrim(); }
function setOut() { const t = V.trim; if (!t) return; t.out = Math.max(vid.currentTime, (t.in || 0) + 0.04); afterTrim(); }
function setA() { V.A = vid.currentTime; if (V.B != null && Math.abs(V.B - V.A) < 0.001) V.B = null; V.drawTimeline(); }
function setB() { V.B = vid.currentTime; if (V.A == null) V.A = 0; V.drawTimeline(); }
function doCut() {
  const t = V.trim; if (!t) return;
  if (V.A == null || V.B == null) { toast('Поставьте метки: A — где начинается лишний кусок, B — где он заканчивается. Потом «✂ Вырезать».'); return; }
  const s = Math.min(V.A, V.B), e = Math.max(V.A, V.B);
  if (e - s < 0.02) return;
  t.cuts = (t.cuts || []).concat([{ start: +s.toFixed(3), end: +e.toFixed(3) }]).sort((a, b) => a.start - b.start);
  V.A = V.B = null; afterTrim(); toast(`Вырезано ${fmtTime(s)} – ${fmtTime(e)}`, 'ok', 2500);
}
$('bSetIn').onclick = setIn; $('bSetOut').onclick = setOut; $('bA').onclick = setA; $('bB').onclick = setB; $('bCut').onclick = doCut;
$('bResetTrim').onclick = () => { const t = V.trim; if (!t) return; t.in = 0; t.out = null; t.cuts = []; V.A = V.B = null; afterTrim(); };
$('bPlay').onclick = () => V.toggle();
$('bStop').onclick = () => stopPlay();
$('bPrevFrame').onclick = () => V.step(-1);
$('bNextFrame').onclick = () => V.step(1);
$('speedSel').onchange = (e) => { vid.playbackRate = Number(e.target.value); store.set('rate', vid.playbackRate); };
$('bFull').onclick = () => { const st = $('stage'); if (document.fullscreenElement) document.exitFullscreen(); else if (st.requestFullscreen) st.requestFullscreen().catch(() => toggleBig(true)); };
document.addEventListener('fullscreenchange', () => { $('bFull').classList.toggle('on', !!document.fullscreenElement); setTimeout(() => { FP._redraw(); cropLayout(); }, 100); });
$('vol').oninput = (e) => { vid.volume = Number(e.target.value); store.set('vol', vid.volume); updMuteIcon(); };
// значок у ползунка показывает то же, что и выключатель в шапке
function updMuteIcon() { setIcon('bMute', S.sound && vid.volume > 0 ? 'vol' : 'mute'); $('bMute').classList.toggle('off', !S.sound); $('bMute').title = S.sound ? 'Звук включён — нажмите, чтобы выключить (как кнопка «Звук» в шапке)' : 'Звук выключен — нажмите, чтобы включить (как кнопка «Звук» в шапке)'; }
// повтор в просмотре (конвертация, из картинок, склейка) — запоминается
S.prevLoop = !!store.get('prevLoop', true); // по умолчанию включён
$('bLoop').classList.toggle('on', S.prevLoop);
$('bLoop').onclick = () => { S.prevLoop = !S.prevLoop; store.set('prevLoop', S.prevLoop); $('bLoop').classList.toggle('on', S.prevLoop); };
$('bMute').onclick = (e) => { e.preventDefault(); setSound(!S.sound); }; // одна кнопка с выключателем в шапке
vid.volume = store.get('vol', 0.8); $('vol').value = vid.volume;
$('bigBtn').onclick = () => toggleBig();
$('stage').addEventListener('dblclick', () => toggleBig());
function toggleBig(on) { S.big = on == null ? !S.big : on; document.body.classList.toggle('big', S.big); setTimeout(() => { V.refreshImage(); V.drawHead(); cropLayout(); }, 50); }
window.addEventListener('resize', () => V.refreshImage());

// ───────────────────────── обрезка кадра мышкой (как в Photoshop) ─────────────────────────
// Рамка в пикселях исходника. Включается кнопкой «✂ Обрезка кадра» (по умолчанию выключено);
// если обрезка задана — лишнее затемняется на кадре всегда.
const CROP = { drag: null };
const cropOnNow = () => { const it = cropItem(); return !!(it && it.settings.cropOn); };
function toggleCrop(v) {
  const it = S.mode === 'convert' ? S.convert.items.find((x) => x.id === S.convert.sel) : null;
  if (!it) return;
  it.settings.cropOn = v == null ? !it.settings.cropOn : v;
  store.set('lastSettings', it.settings); cropLayout(); renderSettings(); refreshItem(it);
}
function cropItem() { return S.mode === 'convert' && V.kind === 'video' && V.item && V.item.settings ? V.item : null; }
function srcDims(it) {
  let w = it.info.width || vid.videoWidth, hh = it.info.height || vid.videoHeight;
  if (Math.abs(it.info.rotation || 0) % 180 === 90) [w, hh] = [hh, w];
  return { w, h: hh };
}
function contentRect() {
  // где на самом деле лежит картинка внутри <video> (object-fit: contain)
  const st = $('stage').getBoundingClientRect(), r = vid.getBoundingClientRect();
  const vw = vid.videoWidth, vh = vid.videoHeight;
  if (!vw || !vh || !r.width) return null;
  const k = Math.min(r.width / vw, r.height / vh);
  const w = vw * k, hh = vh * k;
  return { x: r.left - st.left + (r.width - w) / 2, y: r.top - st.top + (r.height - hh) / 2, w, h: hh };
}
function placeChecker() {
  const ch = $('checker'), r = vid._alphaBg && !vid.hidden && V.kind === 'video' ? contentRect() : null;
  if (!r) { ch.style.display = 'none'; return; }
  Object.assign(ch.style, { display: 'block', left: r.x + 'px', top: r.y + 'px', width: r.w + 'px', height: r.h + 'px' });
}
for (const ev of ['loadedmetadata', 'loadeddata', 'seeked', 'playing']) vid.addEventListener(ev, placeChecker);
try { new ResizeObserver(placeChecker).observe($('stage')); } catch { /* */ }
function cropLayout() {
  const it = cropItem();
  $('cropBtn').hidden = !it;
  $('cropBtn').classList.toggle('on', !!it && !!it.settings.cropOn);
  const L = $('cropLayer');
  if (!it) { L.hidden = true; return; }
  const c = it.settings.crop, rect = contentRect();
  const any = c.l || c.t || c.r || c.b;
  if (!rect || !it.settings.cropOn) { L.hidden = true; return; }
  L.hidden = false;
  L.classList.toggle('tool', true);
  Object.assign(L.style, { left: rect.x + 'px', top: rect.y + 'px', width: rect.w + 'px', height: rect.h + 'px' });
  const d = srcDims(it), kx = rect.w / d.w, ky = rect.h / d.h;
  const box = $('cropBox');
  const bw = Math.max(0, d.w - c.l - c.r), bh = Math.max(0, d.h - c.t - c.b);
  Object.assign(box.style, { left: c.l * kx + 'px', top: c.t * ky + 'px', width: bw * kx + 'px', height: bh * ky + 'px' });
  Object.assign($('cropHole').style, { left: box.style.left, top: box.style.top, width: box.style.width, height: box.style.height });
  box.classList.toggle('low', c.t * ky < 26);
  updCropCalc();
  if (CROP.drag) document.querySelectorAll('#settingsBody input[data-k]').forEach((el) => { el.value = c[el.dataset.k]; });
  $('cropSize').textContent = `${bw} × ${bh}` + (any ? `  ·  слева ${c.l}, сверху ${c.t}` : '  ·  тяните углы или нарисуйте рамку');
}
function cropSet(it, l, t, r, b) {
  const d = srcDims(it), even = (x) => Math.max(0, Math.round(x / 2) * 2);
  l = even(l); t = even(t); r = even(r); b = even(b);
  // минимум 16 пикселей картинки
  if (d.w - l - r < 16) { if (CROP.drag && /w/.test(CROP.drag.h)) l = d.w - r - 16; else r = d.w - l - 16; }
  if (d.h - t - b < 16) { if (CROP.drag && /n/.test(CROP.drag.h)) t = d.h - b - 16; else b = d.h - t - 16; }
  Object.assign(it.settings.crop, { l: clamp(l, 0, d.w - 16), t: clamp(t, 0, d.h - 16), r: clamp(r, 0, d.w - 16), b: clamp(b, 0, d.h - 16) });
  cropLayout();
}
(function cropMouse() {
  const L = $('cropLayer');
  const toSrc = (e) => {
    const it = cropItem(), rect = L.getBoundingClientRect(), d = srcDims(it);
    return { x: clamp((e.clientX - rect.left) / rect.width, 0, 1) * d.w, y: clamp((e.clientY - rect.top) / rect.height, 0, 1) * d.h };
  };
  L.addEventListener('mousedown', (e) => {
    const it = cropItem(); if (!it || !it.settings.cropOn || e.button !== 0) return;
    e.preventDefault(); e.stopPropagation();
    const p = toSrc(e), c = it.settings.crop, d = srcDims(it);
    const hnd = e.target.dataset && e.target.dataset.h;
    if (hnd) CROP.drag = { h: hnd, c0: Object.assign({}, c), p0: p };
    else if (e.target.closest('#cropBox')) CROP.drag = { h: 'move', c0: Object.assign({}, c), p0: p };
    else { CROP.drag = { h: 'new', p0: p }; cropSet(it, p.x, p.y, d.w - p.x - 16, d.h - p.y - 16); }
  });
  window.addEventListener('mousemove', (e) => {
    const dr = CROP.drag; if (!dr) return;
    const it = cropItem(); if (!it) { CROP.drag = null; return; }
    const p = toSrc(e), d = srcDims(it);
    if (dr.h === 'new') {
      const x0 = Math.min(dr.p0.x, p.x), x1 = Math.max(dr.p0.x, p.x), y0 = Math.min(dr.p0.y, p.y), y1 = Math.max(dr.p0.y, p.y);
      cropSet(it, x0, y0, d.w - x1, d.h - y1); return;
    }
    const c0 = dr.c0, dx = p.x - dr.p0.x, dy = p.y - dr.p0.y;
    let { l, t, r, b } = c0;
    if (dr.h === 'move') {
      const mx = clamp(dx, -c0.l, c0.r), my = clamp(dy, -c0.t, c0.b);
      l += mx; r -= mx; t += my; b -= my;
    } else {
      if (/w/.test(dr.h)) l = c0.l + dx;
      if (/e/.test(dr.h)) r = c0.r - dx;
      if (/n/.test(dr.h)) t = c0.t + dy;
      if (/s/.test(dr.h)) b = c0.b - dy;
      // Shift — сохранять пропорции исходного кадра
      if (e.shiftKey && dr.h.length === 2) {
        const ar = d.w / d.h, w = d.w - l - r, hh0 = w / ar;
        if (/n/.test(dr.h)) t = d.h - b - hh0; else b = d.h - t - hh0;
      }
    }
    cropSet(it, l, t, r, b);
  });
  window.addEventListener('mouseup', () => {
    if (!CROP.drag) return;
    CROP.drag = null;
    const it = cropItem(); if (!it) return;
    store.set('lastSettings', it.settings); renderSettings(); refreshItem(it);
  });
})();
$('cropBtn').onclick = () => toggleCrop();
window.addEventListener('resize', cropLayout);

// ───────────────────────── видеовыход и NDI ─────────────────────────
function out(type, data = {}) { if (S.out.open || S.ndi.on) api.outputCmd(Object.assign({ type }, data)); }
let outAskT = 0;
api.onOutputState((st) => { if (st && st.need === 'load' && Date.now() - outAskT > 800) { outAskT = Date.now(); resendCurrent(); } });
function resendCurrent() {
  if (V.kind === 'video' && (vid.info || vEl.currentSrc)) out('load', Object.assign(V.outMsg(), { resync: true }));
  else if (V.kind === 'image' && V.item) out('image', { url: V.item.url, bg: S.slides.cfg.bg, fit: S.slides.cfg.fit, w: S.slides.cfg.w, h: S.slides.cfg.h });
  if (S.out.black) out('black', { on: true });
  out('sound', { on: S.sound });
}
function updateOutBtn() {
  const parts = [];
  if (S.out.open && S.out.info) parts.push(`экран ${S.out.info.index} · ${S.out.info.w}×${S.out.info.h}`);
  if (S.ndi.on) parts.push(`NDI${S.ndi.conns ? ' · ' + S.ndi.conns + ' приём.' : ''}`);
  $('outBtn').classList.toggle('live', parts.length > 0);
  $('outLabel').textContent = parts.length ? 'Выход: ' + parts.join(' + ') : 'Видеовыход: выкл';
}
async function renderOutMenu() {
  const m = $('outMenu');
  const ds = await api.displays();
  m.replaceChildren();
  m.append(h('h4', {}, `Дисплеи — подключено ${ds.length}`));
  for (const d of ds) {
    const on = S.out.open && S.out.display === d.id;
    m.append(h('div', { class: 'disp' + (on ? ' on' : ''), title: on ? 'Сейчас вывод сюда. Нажмите, чтобы выключить' : 'Вывести сюда во весь экран', onclick: () => (on ? closeOut() : openOut(d)) },
      h('div', { class: 'scr' }, d.index),
      h('div', { style: { flex: 1 } },
        h('div', {}, d.label + (d.primary ? ' (основной)' : '')),
        h('div', { class: 'dim' }, `${d.w}×${d.h}${d.scale && d.scale !== 1 ? ' · масштаб ' + Math.round(d.scale * 100) + '%' : ''}${d.hz ? ' · ' + Math.round(d.hz) + ' Гц' : ''}`),
        d.current ? h('div', { class: 'dim' }, 'здесь окно программы') : null),
      on ? h('span', { class: 'livetag' }, 'ВЫХОД') : null));
  }
  if (ds.length < 2) m.append(h('div', { class: 'hint dim', style: { margin: '4px 0 6px' } }, 'Подключите второй монитор, проектор или LED-процессор (HDMI / DP) — он сразу появится в этом списке.'));
  m.append(h('h4', { style: { marginTop: '10px' } }, 'Картинка на экране'));
  const dsp = S.out.info || ds.find((d) => d.id === S.out.display) || ds.find((d) => !d.current) || ds[0];
  if (!S.out.rect) S.out.rect = { w: dsp ? dsp.w : 1920, h: dsp ? dsp.h : 1080, x: 0, y: 0 };
  const saveOut = () => store.set('out', { fit: S.out.fit, rect: S.out.rect });
  m.append(seg(S.out.fit, [['contain', 'Вписать'], ['cover', 'Заполнить'], ['fill', 'Растянуть'], ['exact', 'Точно']], (v) => { S.out.fit = v; saveOut(); out('fit', { fit: v, rect: S.out.rect }); renderOutMenu(); }));
  if (S.out.fit === 'exact') {
    const r = S.out.rect;
    const ni = (k, label) => h('label', { class: 'cx-f' }, h('span', {}, label), h('input', { type: 'number', value: r[k], step: 1, min: k === 'w' || k === 'h' ? 1 : null,
      oninput: (e) => { r[k] = Math.round(Number(e.target.value) || 0); if ((k === 'w' || k === 'h') && r[k] < 1) r[k] = 1; saveOut(); out('fit', { fit: 'exact', rect: r }); } }));
    m.append(h('div', { class: 'exact' },
      h('div', { class: 'exact-g' }, h('div', { class: 'exact-t' }, 'Размер'), ni('w', 'Ш'), ni('h', 'В')),
      h('div', { class: 'exact-g' }, h('div', { class: 'exact-t' }, 'Позиция от левого верхнего угла'), ni('x', 'X'), ni('y', 'Y'))),
      h('div', { class: 'hint dim', style: { marginTop: '4px' } }, `В пикселях экрана${dsp ? ` (${dsp.w}×${dsp.h})` : ''}. Картинка растягивается точно в этот прямоугольник.`),
      h('div', { class: 'row' }, h('button', { class: 'btn sm ghost', onclick: () => { S.out.rect = { w: dsp ? dsp.w : 1920, h: dsp ? dsp.h : 1080, x: 0, y: 0 }; saveOut(); out('fit', { fit: 'exact', rect: S.out.rect }); renderOutMenu(); } }, 'Во весь экран')));
  }
  const live = S.out.open || S.ndi.on;
  m.append(h('div', { class: 'row' },
    h('button', { class: 'btn sm' + (S.out.black ? ' danger' : ' ghost'), disabled: !live, onclick: () => { S.out.black = !S.out.black; out('black', { on: S.out.black }); renderOutMenu(); } }, S.out.black ? '■ Убрать чёрный' : '■ Затемнить'),
    h('button', { class: 'btn sm' + (S.out.test ? ' danger' : ' ghost'), disabled: !live, onclick: () => { S.out.test = !S.out.test; out('test', { on: S.out.test }); renderOutMenu(); } }, 'Тестовая таблица'),
    S.out.open ? h('button', { class: 'btn sm danger', title: 'Ctrl+Shift+D (⌘+Shift+D на Mac) — работает, даже если выход закрыл программу', onclick: closeOut }, 'Выключить экран · Ctrl+Shift+D') : null));
  m.append(h('div', { class: 'hint dim', style: { marginTop: '6px' } }, 'Если выход закрыл программу — Ctrl+Shift+D (⌘+Shift+D на Mac) или Esc выключит его.'));
  m.append(ndiBlock());
}
// NDI может идти в любом разрешении: готовые размеры или своё (чётные числа, 16…7680)
const NDI_SIZES = ['1280x720', '1920x1080', '2560x1440', '3840x2160', '1080x1920'];
const ndiEven = (v) => Math.max(16, Math.min(7680, Math.round((Number(v) || 0) / 2) * 2));
function ndiBlock() {
  const n = S.ndi;
  const box = h('div', { class: 'ndi' }, h('h4', { style: { marginTop: '12px' } }, 'NDI — вывод в сеть'));
  if (!CAPS.ndi) {
    box.append(h('div', { class: 'hint dim' }, 'NDI недоступен' + (CAPS.ndiError ? ': ' + CAPS.ndiError : '') + '.'));
    return box;
  }
  const restart = () => { if (n.on) startNdi(); };
  box.append(
    h('div', { class: 'inline' },
      h('button', { class: 'btn sm ' + (n.on ? 'danger' : ''), onclick: () => (n.on ? stopNdi() : startNdi()) }, n.on ? '■ Выключить NDI' : '▶ Включить NDI'),
      h('span', { class: n.on ? 'ok' : 'dim' }, n.on ? `${n.fullName || n.name} · приёмников: ${n.conns}` : 'выключен')),
    h('div', { class: 'row2', style: { marginTop: '8px' } },
      field('Имя источника', h('input', { type: 'text', value: n.name, onchange: (e) => { n.name = e.target.value.trim() || 'VLP'; saveNdi(); restart(); } })),
      field('Разрешение', sel(!n.custom && NDI_SIZES.includes(n.size) ? n.size : 'custom', NDI_SIZES.map((x) => ({ v: x, t: x.replace('x', '×') })).concat([{ v: 'custom', t: 'Своё…' }]), (v) => {
        if (v === 'custom') n.custom = true; // свои числа начинаются с текущего размера
        else { n.size = v; n.custom = false; }
        saveNdi(); restart(); if (!$('outMenu').hidden) renderOutMenu();
      }))),
    n.custom || !NDI_SIZES.includes(n.size) ? (() => {
      const [cw, chh] = n.size.split('x').map(Number);
      const setSz = (w, hh) => { w = ndiEven(w); hh = ndiEven(hh); n.size = `${w}x${hh}`; n.custom = true; saveNdi(); restart(); if (!$('outMenu').hidden) renderOutMenu(); };
      return h('div', { class: 'row2' },
        field('Ширина, px', numIn(cw, (v) => setSz(v, cw), { min: 16, max: 7680, step: 2 })),
        field('Высота, px', numIn(chh, (v) => setSz(cw, v), { min: 16, max: 7680, step: 2 })));
    })() :'', // пусто, а не null: append превратил бы null в надпись «null»
    h('div', { class: 'row2' },
      field('Кадров/с', sel(String(n.fps), [24, 25, 29.97, 30, 50, 59.94, 60].map((x) => ({ v: String(x), t: String(x) })), (v) => { n.fps = Number(v); saveNdi(); restart(); })),
      field('Вписывание', sel(n.fit, [{ v: 'contain', t: 'Вписать' }, { v: 'cover', t: 'Заполнить' }, { v: 'fill', t: 'Растянуть' }], (v) => { n.fit = v; saveNdi(); out('fit', { fit: v, target: 'ndi' }); }))),
    ck('Альфа-канал', n.alpha, (v) => { n.alpha = v; saveNdi(); restart(); }, 'Прозрачные места ролика или картинки уходят в NDI прозрачными'),
    h('div', { class: 'hint dim' }, n.alpha ? 'Прозрачность идёт в NDI: Resolume, vMix и OBS получат картинку с альфой.' : 'Прозрачные места идут в NDI на чёрном.'),
    h('div', { class: 'hint dim' }, 'Звук идёт в NDI вместе с картинкой. Источник виден в Resolume, vMix, OBS, NDI Studio Monitor в этой же сети.'));
  return box;
}
function saveNdi() { store.set('ndi', { name: S.ndi.name, size: S.ndi.size, custom: !!S.ndi.custom, fps: S.ndi.fps, fit: S.ndi.fit, alpha: !!S.ndi.alpha }); }
async function startNdi() {
  const [w, hh] = S.ndi.size.split('x').map(Number);
  const r = await api.ndiStart({ name: S.ndi.name, w, h: hh, fps: S.ndi.fps, fit: S.ndi.fit, alpha: !!S.ndi.alpha });
  if (!r.ok) { toast(r.error, 'err', 9000); return; }
  S.ndi.on = true; updateOutBtn();
  setTimeout(resendCurrent, 700);
  if (!$('outMenu').hidden) renderOutMenu();
}
async function stopNdi() { await api.ndiStop(); S.ndi.on = false; S.ndi.conns = 0; updateOutBtn(); if (!$('outMenu').hidden) renderOutMenu(); }
api.onNdiStatus((st) => {
  const was = S.ndi.conns;
  S.ndi.on = !!st.on; S.ndi.conns = st.connections || 0; S.ndi.fullName = st.name;
  if (st.on && S.ndi.conns > was) toast(`NDI: подключился приёмник (${S.ndi.conns})`, 'ok', 2500);
  updateOutBtn();
  if (was !== S.ndi.conns && !$('outMenu').hidden) renderOutMenu();
});
async function openOut(d) {
  if (d.current && !(await confirmSelf())) return;
  const r = await api.openOutput(d.id, { fit: S.out.fit, rect: S.out.rect });
  if (!r.ok) { toast(r.error || 'Не удалось открыть выход', 'err'); return; }
  S.out.open = true; S.out.display = d.id; S.out.info = d; S.out.test = false;
  updateOutBtn();
  setTimeout(resendCurrent, 600);
  $('outMenu').hidden = true;
}
function confirmSelf() {
  return new Promise((res) => modal((box, close) => {
    box.append(h('h2', {}, 'Вывести на этот же экран?'), h('p', {}, 'Окно выхода закроет программу целиком. Погасить выход: Ctrl+Shift+D (⌘+Shift+D на Mac) или Esc.'),
      h('div', { style: { display: 'flex', gap: '8px', justifyContent: 'flex-end' } }, h('button', { class: 'btn ghost', onclick: () => { close(); res(false); } }, 'Отмена'), h('button', { class: 'btn', onclick: () => { close(); res(true); } }, 'Вывести')));
  }));
}
function closeOut() { api.closeOutput(); }
api.onOutputClosed(() => { S.out.open = false; S.out.display = null; S.out.info = null; updateOutBtn(); if (!$('outMenu').hidden) renderOutMenu(); });
api.onDisplaysChanged((d) => {
  if (d && d.kind === 'added') toast('Подключён дисплей: ' + d.label, 'ok');
  if (d && d.kind === 'removed') toast('Отключён дисплей: ' + d.label + (S.out.open ? '' : ''), 'err');
  if (!$('outMenu').hidden) renderOutMenu();
});
$('soundBtn').onclick = () => setSound(!S.sound);
// предел видеокарты и её название приходят из фона после запуска
if (api.onCapsUpdate) api.onCapsUpdate((d) => { if (!CAPS) return; Object.assign(CAPS, d); if (S.mode === 'convert' || S.mode === 'slides' || S.mode === 'merge') renderSettings(); });
I18N.onChange(() => { updProjBtn(); renderSettings(); }); // окошко видеокарты и подсказки собираются на нужном языке
$('projBtn').onclick = (e) => { e.stopPropagation(); const m = $('projMenu'); m.hidden = !m.hidden; if (!m.hidden) renderProjMenu(); };
document.addEventListener('click', (e) => { const m = $('projMenu'); if (!m.hidden && !m.contains(e.target)) m.hidden = true; });
$('outBtn').onclick = (e) => { e.stopPropagation(); const m = $('outMenu'); m.hidden = !m.hidden; if (!m.hidden) renderOutMenu(); };
document.addEventListener('click', (e) => { if (!$('outMenu').hidden && !$('outMenu').contains(e.target) && document.body.contains(e.target)) $('outMenu').hidden = true; });

// ───────────────────────── значки кнопок управления ─────────────────────────
const SVG = (d) => `<svg viewBox="0 0 24 24" aria-hidden="true">${d}</svg>`;
const ICONS = {
  play: SVG('<path d="M7 4.5v15a1 1 0 0 0 1.5.86l12-7.5a1 1 0 0 0 0-1.72l-12-7.5A1 1 0 0 0 7 4.5z"/>'),
  pause: SVG('<rect x="5.5" y="4" width="4.5" height="16" rx="1.2"/><rect x="14" y="4" width="4.5" height="16" rx="1.2"/>'),
  stop: SVG('<rect x="5" y="5" width="14" height="14" rx="2"/>'),
  prevFrame: SVG('<rect x="4" y="5" width="3" height="14" rx="1"/><path d="M19.5 5.6v12.8a1 1 0 0 1-1.55.83L9.6 13.66a2 2 0 0 1 0-3.32l8.35-5.57a1 1 0 0 1 1.55.83z"/>'),
  nextFrame: SVG('<rect x="17" y="5" width="3" height="14" rx="1"/><path d="M4.5 5.6v12.8a1 1 0 0 0 1.55.83l8.35-5.57a2 2 0 0 0 0-3.32L6.05 4.77A1 1 0 0 0 4.5 5.6z"/>'),
  prev: SVG('<rect x="3.5" y="5" width="2.6" height="14" rx="1"/><path d="M13 6v12a.9.9 0 0 1-1.4.75L4.8 13.6a2 2 0 0 1 0-3.2l6.8-5.15A.9.9 0 0 1 13 6z"/><path d="M21 6v12a.9.9 0 0 1-1.4.75l-6.8-5.15a2 2 0 0 1 0-3.2l6.8-5.15A.9.9 0 0 1 21 6z"/>'),
  next: SVG('<rect x="17.9" y="5" width="2.6" height="14" rx="1"/><path d="M11 6v12a.9.9 0 0 0 1.4.75l6.8-5.15a2 2 0 0 0 0-3.2l-6.8-5.15A.9.9 0 0 0 11 6z"/><path d="M3 6v12a.9.9 0 0 0 1.4.75l6.8-5.15a2 2 0 0 0 0-3.2L4.4 5.25A.9.9 0 0 0 3 6z"/>'),
  full: SVG('<path d="M4 9V5a1 1 0 0 1 1-1h4v2H6v3zm11-5h4a1 1 0 0 1 1 1v4h-2V6h-3zm5 11v4a1 1 0 0 1-1 1h-4v-2h3v-3zM9 20H5a1 1 0 0 1-1-1v-4h2v3h3z"/>'),
  vol: SVG('<path d="M4 9.5h3.2L12 5.2v13.6l-4.8-4.3H4a1 1 0 0 1-1-1v-3a1 1 0 0 1 1-1z"/><path d="M15.5 8.3a5 5 0 0 1 0 7.4l-1.3-1.4a3.1 3.1 0 0 0 0-4.6zM18.3 5.5a9 9 0 0 1 0 13l-1.4-1.4a7 7 0 0 0 0-10.2z"/>'),
  mute: SVG('<path d="M4 9.5h3.2L12 5.2v13.6l-4.8-4.3H4a1 1 0 0 1-1-1v-3a1 1 0 0 1 1-1z"/><path d="M15.3 9.1l1.4-1.4 2.3 2.3 2.3-2.3 1.4 1.4-2.3 2.3 2.3 2.3-1.4 1.4-2.3-2.3-2.3 2.3-1.4-1.4 2.3-2.3z"/>'),
};
function setIcon(id, name) { const b = $(id); if (b && b.dataset.icon !== name) { b.innerHTML = ICONS[name]; b.dataset.icon = name; } }
setIcon('bPrevFrame', 'prevFrame'); setIcon('bPlay', 'play'); setIcon('bStop', 'stop'); setIcon('bNextFrame', 'nextFrame'); setIcon('bFull', 'full'); setIcon('bMute', 'vol');

// ───────────────────────── плеер ─────────────────────────
const PL_RE = /\.m3u8?$/i;
function uniqueListName(base) {
  const names = new Set(S.player.lists.map((x) => x.name));
  if (!names.has(base)) return base;
  for (let n = 2; ; n++) if (!names.has(`${base} (${n})`)) return `${base} (${n})`;
}
function newPlaylist(name) {
  const p = S.player, L = { id: 'pl' + uid(), name: uniqueListName(name || `Плейлист ${p.lists.length + 1}`), items: [], sel: null };
  p.lists.push(L); p.cur = L.id;
  if (S.mode === 'player') renderList();
  return L;
}
function switchPlaylist(id) {
  const p = S.player; if (p.cur === id) return;
  p.cur = id;
  const L = curList();
  // ничего не играет — в просмотре заставка, выбран первый ролик новой вкладки
  if (!p.live) { const it = L.items.find((x) => x.id === L.sel) || L.items[0]; if (it) L.sel = it.id; if (V.item) V.clear(); }
  renderList();
}
function renamePlaylist(id) {
  const L = S.player.lists.find((x) => x.id === id); if (!L) return;
  modal((box, close) => {
    const inp = h('input', { type: 'text', value: L.name, maxlength: 60, style: { width: '100%' } });
    const ok = () => { const v = inp.value.trim(); if (v) { L.name = v; renderList(); } close(); };
    inp.onkeydown = (e) => { if (e.key === 'Enter') ok(); };
    box.append(h('h2', {}, 'Название плейлиста'), inp,
      h('div', { style: { display: 'flex', gap: '8px', justifyContent: 'flex-end', marginTop: '12px' } },
        h('button', { class: 'btn ghost', onclick: close }, 'Отмена'), h('button', { class: 'btn primary', onclick: ok }, 'Готово')));
    setTimeout(() => { inp.focus(); inp.select(); }, 30);
  });
}
function deletePlaylist(id) {
  const p = S.player, L = p.lists.find((x) => x.id === id); if (!L) return;
  const doIt = () => {
    if (p.live === id) stopPlay();
    p.lists = p.lists.filter((x) => x.id !== id);
    if (!p.lists.length) p.lists.push({ id: 'pl' + uid(), name: 'Плейлист 1', items: [], sel: null });
    if (p.cur === id) p.cur = p.lists[0].id;
    renderList();
  };
  if (!L.items.length) { doIt(); return; }
  modal((box, close) => box.append(h('h2', {}, `Закрыть плейлист «${L.name}»?`),
    h('p', {}, `В нём ${L.items.length} роликов. Файлы на диске не удаляются. Сохранённый файл плейлиста можно открыть снова.`),
    h('div', { style: { display: 'flex', gap: '8px', justifyContent: 'flex-end', marginTop: '12px' } },
      h('button', { class: 'btn ghost', onclick: close }, 'Отмена'), h('button', { class: 'btn danger', onclick: () => { close(); doIt(); } }, 'Закрыть плейлист'))));
}
function renderPlTabs() {
  const box = $('plTabs'), p = S.player;
  box.hidden = S.mode !== 'player';
  if (box.hidden) return;
  box.replaceChildren(...p.lists.map((L) => {
    const x = h('span', { class: 'x', title: 'Закрыть плейлист', onclick: (e) => { e.stopPropagation(); deletePlaylist(L.id); } }, '✕');
    return h('button', { class: 'pl-tab' + (L.id === p.cur ? ' on' : ''), title: 'Двойной клик — переименовать', onclick: () => switchPlaylist(L.id), ondblclick: () => renamePlaylist(L.id) },
      p.live === L.id ? h('span', { class: 'live', title: 'Сейчас в эфире' }) : null, L.name, h('span', { class: 'n' }, L.items.length), p.lists.length > 1 ? x : null);
  }), h('button', { class: 'pl-tab add', title: 'Новый плейлист', onclick: () => newPlaylist() }, '+ Плейлист'));
  const on = box.querySelector('.pl-tab.on'); if (on) on.scrollIntoView({ block: 'nearest', inline: 'nearest' });
}
async function savePlaylist() {
  const L = curList(), p = S.player;
  if (!L.items.length) { toast('Плейлист пуст — нечего сохранять', 'err'); return; }
  const r = await api.playlistSave({ name: L.name, loop: p.loop, auto: p.auto, gap: p.gap, items: L.items.map((it) => ({ path: it.path, duration: it.info && it.info.duration })) });
  if (r && r.ok) toast('Плейлист сохранён: ' + baseName(r.file), 'ok');
}
async function openPlaylistFile(r) {
  if (!r || !r.ok) { toast('Не удалось открыть плейлист' + (r && r.error ? ': ' + r.error : ''), 'err'); return; }
  if (!r.paths.length) { toast(`В плейлисте «${r.name}» нет роликов`, 'err'); return; }
  // пустую единственную вкладку занимаем, иначе — новая
  const p = S.player, only = p.lists.length === 1 && !p.lists[0].items.length;
  const L = only ? Object.assign(p.lists[0], { name: r.name }) : newPlaylist(r.name);
  p.cur = L.id;
  if (r.settings) { if (r.settings.loop) p.loop = r.settings.loop; if (r.settings.auto != null) p.auto = !!r.settings.auto; if (r.settings.gap != null) p.gap = +r.settings.gap || 0; }
  if (S.mode !== 'player') setMode('player'); else renderList();
  await addPaths(r.paths, 'player', { autoplay: false, list: L });
  toast(`Открыт плейлист «${L.name}»: ${r.paths.length} роликов` + (r.missing ? `, не найдено файлов: ${r.missing}` : ''), r.missing ? 'err' : 'ok', r.missing ? 7000 : 3500);
}
async function openPlaylists() { for (const r of await api.playlistOpen()) await openPlaylistFile(r); }
// плейлисты хранятся между запусками (пути файлов)
let plSaved = '';
function persistPlaylists() {
  const p = S.player;
  const data = JSON.stringify({ cur: p.cur, lists: p.lists.map((L) => ({ id: L.id, name: L.name, paths: L.items.map((it) => it.path) })) });
  if (data !== plSaved) { plSaved = data; store.set('playlists', JSON.parse(data)); }
}
async function restorePlaylists() {
  const d = store.get('playlists', null), p = S.player;
  if (!d || !Array.isArray(d.lists) || !d.lists.length) return;
  p.lists = d.lists.map((L) => ({ id: L.id || 'pl' + uid(), name: L.name || 'Плейлист', items: [], sel: null, paths: L.paths || [] }));
  p.cur = p.lists.some((L) => L.id === d.cur) ? d.cur : p.lists[0].id;
  plSaved = JSON.stringify(d);
  for (const L of p.lists) { const ps = L.paths; delete L.paths; if (ps.length) await addPaths(ps, 'player', { autoplay: false, list: L }); }
  if (S.mode === 'player') renderList();
}
setInterval(persistPlaylists, 2000);

// ── пределы разрешения (проверено на ffmpeg программы; на видеокартах — типичные значения, точный предел своей видеокарты
// программа узнаёт при запуске). side — наибольшая сторона, mp — наибольшая площадь кадра в мегапикселях.
const LIMITS = {
  h264: { name: 'H.264', side: 16384, mp: 262, play: 4096 },
  hevc: { name: 'H.265', side: 32768, mp: 200, play: 8192 },
  prores: { name: 'ProRes', side: 65535, mp: 134, mpAlpha: 67, cpuPlay: true },
  hap: { name: 'HAP', side: 32768, mp: 134, tex: 16384 },
  dxv: { name: 'DXV', side: 32768, mp: 134, tex: 16384 },
  vp9: { name: 'VP9', side: 16384, mp: 67 },
  av1: { name: 'AV1', w: 16384, h: 8704, mp: 142, play: 8192 },
  qtrle: { name: 'QuickTime Animation', side: 65535, mp: 134, cpuPlay: true },
  gif: { name: 'GIF', side: 65535, mp: 134, cpuPlay: true },
  png: { name: 'PNG', side: 65535, mp: 134, cpuPlay: true },
};
const HW_NAMES = { nvenc: 'NVIDIA', qsv: 'Intel', amf: 'AMD', videotoolbox: 'Mac' };
/** Совет под строкой «На выходе»: кто кодирует, не превышен ли предел, чем будут играть. [{lvl:'ok'|'warn'|'err', t}] */
function sizeAdvice(s, W, H) {
  const L = LIMITS[s.codec]; if (!L || !W || !H || !CAT) return [];
  const en = window.I18N && I18N.lang === 'en', X = (ru, e) => (en ? e : ru);
  const out = [], mp = (W * H) / 1e6, fmt = (n) => n.toLocaleString(en ? 'en-US' : 'ru-RU').replace(/\s/g, '\u00a0'); // пробел в числе — неразрывный
  const codec = CAT.CODECS.find((c) => c.id === s.codec) || { variants: [] };
  const v = codec.variants.find((x) => x.id === s.variant) || {};
  const maxMp = v.alpha && L.mpAlpha ? L.mpAlpha : L.mp;
  const lim = L.w ? `${fmt(L.w)} × ${fmt(L.h)}` : X(`сторона до ${fmt(L.side)}`, `side up to ${fmt(L.side)}`);
  if ((L.w ? W > L.w || H > L.h : W > L.side || H > L.side) || mp > maxMp) {
    out.push({ lvl: 'err', t: X(`${L.name} так не закодирует: предел — ${lim}, кадр до ≈${maxMp} Мп. Уменьшите кадр или разрежьте его на части.`,
      `${L.name} cannot encode this: the limit is ${lim}, frame up to ≈${maxMp} MP. Make the frame smaller or split it.`) });
    return out;
  }
  if (!codec.hw) out.push({ lvl: 'ok', t: X('Кодирует процессор.', 'Encoded on the CPU.') });
  // как будут играть
  if (L.tex && (W > L.tex || H > L.tex)) out.push({ lvl: 'err', t: X(`При показе видеокарта не загрузит такой ${L.name}: текстура до ${fmt(L.tex)} по стороне. Resolume и медиасерверы его не сыграют — уменьшите кадр или разрежьте.`, `A GPU cannot load this ${L.name} for playback: textures are limited to ${fmt(L.tex)} per side. Resolume and media servers will not play it — make it smaller or split it.`) });
  else if (L.play && (W > L.play || H > L.play)) out.push({ lvl: 'warn', t: X(`При показе видеокарта не распакует ${L.name} больше ${fmt(L.play)} по стороне — играть будет процессор (тяжело), железные плееры могут не открыть. Для LED лучше DXV / HAP.`, `For playback a GPU will not decode ${L.name} larger than ${fmt(L.play)} per side — the CPU will (heavy), hardware players may refuse it. For LED, DXV / HAP is better.`) });
  else if (L.cpuPlay && mp > 9) out.push({ lvl: 'warn', t: X(`${L.name} распаковывает процессор — кадр ${mp.toFixed(1)} Мп будет играть тяжело. Для показа лучше DXV / HAP.`, `${L.name} is decoded by the CPU — a ${mp.toFixed(1)} MP frame will play heavily. For playback, DXV / HAP is better.`) });
  if (mp > 60) out.push({ lvl: 'warn', t: X(`Кадр ${mp.toFixed(0)} Мп: нужно много оперативной памяти — около ${Math.ceil(W * H * 4 * 10 / 2 ** 30)} ГБ свободной.`, `A ${mp.toFixed(0)} MP frame needs a lot of memory — about ${Math.ceil(W * H * 4 * 10 / 2 ** 30)} GB free.`) });
  return out;
}

// ── примерное время кодирования: скорость (Мп/с) — из замера на этом компьютере, потом уточняется по настоящим конвертациям
const BENCH = new Map();
const speedKey = (s, hw) => `${s.codec}|${s.variant}|${hw ? 'gpu' : 'cpu'}|${hw ? '' : s.speed || 'medium'}`; // качество на скорость почти не влияет
function encSpeed(s, hw) {
  const k = speedKey(s, hw), learned = (store.get('speedLearn', {}) || {})[k];
  if (learned) return learned;
  const b = BENCH.get(k);
  if (b === undefined) {
    BENCH.set(k, null); // замер идёт
    api.bench({ codec: s.codec, variant: s.variant, hw, speed: hw ? '' : s.speed || 'medium', quality: 'high' }).then((r) => { BENCH.set(k, r && r.ok ? r.mpps : 0); if (S.mode === 'convert') renderSettings(); }).catch(() => BENCH.set(k, 0));
  }
  return b || null; // null — ещё считаем, 0 — не получилось
}
function itemFrames(s, it) {
  const fps = s.fps && s.fps !== 'source' ? Number(s.fps) : (it.info && it.info.fps) || 25;
  return (keptDuration(it) / (Number(s.playSpeed) || 1)) * fps;
}
function fmtDur(sec) {
  const en = window.I18N && I18N.lang === 'en';
  if (sec < 1) return en ? '< 1 s' : '< 1 с';
  if (sec < 60) return `~${Math.ceil(sec)} ${en ? 's' : 'с'}`;
  const m = Math.floor(sec / 60), ss = Math.round(sec % 60);
  if (m < 60) return `~${m} ${en ? 'min' : 'мин'}${ss && m < 10 ? ` ${ss} ${en ? 's' : 'с'}` : ''}`;
  return `~${Math.floor(m / 60)} ${en ? 'h' : 'ч'} ${String(m % 60).padStart(2, '0')} ${en ? 'min' : 'мин'}`;
}
// по завершении задания — запоминаем реальную скорость (только если задание шло одно, без соседей)
function learnSpeed(j) {
  try {
    const sp = j.spec; if (!sp || sp.kind !== 'convert' || !j.solo || !j.W || !j.started || !j.finished) return;
    const sec = (j.finished - j.started) / 1000; if (sec < 3) return;
    const fps = sp.settings.fps && sp.settings.fps !== 'source' ? Number(sp.settings.fps) : (sp.info && sp.info.fps) || 25;
    const mpps = (j.outDur || 0) * fps * j.W * j.H / 1e6 / sec; if (!(mpps > 0)) return;
    const hwUsed = !!(sp.settings.hw && !(j.warnings || []).some((w) => /процессор|CPU/.test(w)));
    const k = speedKey(sp.settings, hwUsed), all = store.get('speedLearn', {}) || {};
    all[k] = all[k] ? +(all[k] * 0.5 + mpps * 0.5).toFixed(2) : +mpps.toFixed(2);
    store.set('speedLearn', all);
  } catch { /* */ }
}

// ── овальный переключатель «CPU | GPU (название карты)» вместо галочки «Кодировать видеокартой»
function encSwitch(s, c, v, onChange) {
  const en = window.I18N && I18N.lang === 'en', X = (ru, e) => (en ? e : ru);
  const enc = CAPS && CAPS.hw && CAPS.hw[c.hw];
  const card = (CAPS && CAPS.gpu) || (enc ? HW_NAMES[enc.split('_')[1]] : '') || '';
  const gpuOk = !!enc && !v.alpha;
  const why = !enc ? X(`Видеокарта не кодирует ${(LIMITS[c.id] || {}).name || c.name}`, `The GPU cannot encode ${(LIMITS[c.id] || {}).name || c.name}`) : v.alpha ? X('С альфой видеокарта не кодирует', 'The GPU does not encode with alpha') : '';
  const useGpu = gpuOk && !!s.hw;
  const side = (on, label, sub, ok, val, title) => h('button', { type: 'button', class: 'es-side' + (on ? ' on' : '') + (ok ? '' : ' dis'), title, disabled: !ok,
    onclick: () => { if (!ok || !!s.hw === val) return; s.hw = val; onChange(); } }, h('b', {}, label), sub ? h('span', {}, sub) : null);
  return h('div', { class: 'encswitch' + (useGpu ? ' gpu' : ' cpu'), 'data-no-tr': '' },
    side(!useGpu, 'CPU', X('процессор', 'processor'), true, false, X('Кодировать процессором', 'Encode on the CPU')),
    side(useGpu, 'GPU', card || X('видеокарта', 'graphics card'), gpuOk, true, gpuOk ? X('Кодировать видеокартой — в разы быстрее', 'Encode on the GPU — several times faster') : why));
}

// ── окошко «Видеокарта»: какая карта, до какого размера кодирует, и пойдёт ли этот файл через неё (зелёное) или нет (красное)
function gpuBox(s, o, c, v) {
  const en = window.I18N && I18N.lang === 'en', X = (ru, e) => (en ? e : ru);
  const enc = CAPS && CAPS.hw && CAPS.hw[c.hw];
  const card = (CAPS && CAPS.gpu) || (enc ? HW_NAMES[enc.split('_')[1]] : '') || X('Видеокарта', 'GPU');
  const L = LIMITS[c.id] || { name: c.name };
  const head = null; // название карты теперь на переключателе «CPU | GPU»; void card
  void card;
  const anyHw = CAPS && CAPS.hw && Object.keys(CAPS.hw).length;
  if (!enc) return h('div', { class: 'gpubox no', 'data-no-tr': '' }, head, h('div', { class: 'gb-status' }, anyHw
    ? X(`✕ Эта видеокарта не кодирует ${L.name} — кодирует процессор.`, `✕ This GPU cannot encode ${L.name} — the CPU will.`)
    : X('✕ Видеокарта, которая умеет кодировать видео, не найдена — кодирует процессор.', '✕ No GPU that can encode video was found — the CPU will encode.')));
  if (v.alpha) return h('div', { class: 'gpubox no', 'data-no-tr': '' }, head, h('div', { class: 'gb-status' }, X('✕ С альфой видеокарта не кодирует — кодирует процессор.', '✕ The GPU does not encode with alpha — the CPU will.')));
  const m = CAPS.hwMax && CAPS.hwMax[c.hw];
  const fits = (W, H) => !m || (W <= m.w && H <= m.h && (!m.area || W * H <= m.area));
  // пределы по обоим кодекам, которые умеет эта видеокарта
  const lim = ['h264', 'hevc'].filter((k) => CAPS.hw[k]).map((k) => { const mm = CAPS.hwMax && CAPS.hwMax[k]; return h('div', { class: 'gb-row' + (k === c.id ? ' cur' : '') }, h('span', {}, LIMITS[k].name), h('span', {}, mm ? X('до ', 'up to ') + mm.w + '\u00a0×\u00a0' + mm.h : CAPS.hwMax ? X('предел не измерен', 'not measured') : X('предел измеряется…', 'measuring the limit…'))); });
  // какие файлы: этот, или все отмеченные в режиме «Все отмеченные»
  const marked = S.mode === 'convert' && S.convert.group ? S.convert.items.filter((x) => x.checked !== false && !x.error && x.info) : [];
  const list = marked.length > 1 && marked.some((x) => x.settings === s || x.info === o.info) ? marked.map((x) => ({ n: baseName(x.path), e: estimateSize(s, x.info) })) : [{ n: '', e: estimateSize(s, o.info) }];
  const ok = list.filter((x) => x.e && fits(x.e.W, x.e.H)), bad = list.filter((x) => x.e && !fits(x.e.W, x.e.H));
  let status, cls;
  if (!s.hw) { status = X('Выбран CPU — кодирует процессор.', 'CPU selected — the processor encodes.'); cls = 'off'; }
  else if (list.length === 1) {
    const e = list[0].e; if (!e) return h('div', { class: 'gpubox', 'data-no-tr': '' }, head, h('div', { class: 'gb-lim' }, ...lim));
    status = fits(e.W, e.H) ? X(`✓ ${e.W} × ${e.H} — кодирует видеокарта`, `✓ ${e.W} × ${e.H} — encoded on the GPU`) : X(`✕ ${e.W} × ${e.H} — больше предела, кодирует процессор`, `✕ ${e.W} × ${e.H} — over the limit, the CPU encodes`);
    cls = fits(e.W, e.H) ? 'yes' : 'no';
  } else {
    const fl = (n) => (en ? (n === 1 ? 'file' : 'files') : n % 10 === 1 && n % 100 !== 11 ? 'файл' : [2, 3, 4].includes(n % 10) && ![12, 13, 14].includes(n % 100) ? 'файла' : 'файлов');
    status = !bad.length ? X(`✓ Все ${ok.length} ${fl(ok.length)} — видеокартой`, `✓ All ${ok.length} ${fl(ok.length)} — on the GPU`)
      : !ok.length ? X(`✕ Все ${bad.length} ${fl(bad.length)} больше предела — процессором`, `✕ All ${bad.length} ${fl(bad.length)} are over the limit — on the CPU`)
        : X(`Видеокартой: ${ok.length}, процессором: ${bad.length} (больше предела: ${bad.map((x) => x.n).join(', ')})`, `GPU: ${ok.length}, CPU: ${bad.length} (over the limit: ${bad.map((x) => x.n).join(', ')})`);
    cls = !bad.length ? 'yes' : !ok.length ? 'no' : 'mix';
  }
  // примерное время: процессором и видеокартой — на файл (или на все отмеченные)
  const items = S.mode !== 'convert' ? [] : list.length > 1 ? marked : [S.convert.items.find((x) => x.settings === s || x.info === o.info)].filter(Boolean); // время — для конвертации
  const cpu = encSpeed(s, false), gpu = encSpeed(s, true);
  const tFor = (it, sp) => { const e = estimateSize(s, it.info); return e && sp ? itemFrames(s, it) * e.W * e.H / 1e6 / sp : null; };
  const sum = (sp, onlyFit) => { let t = 0; for (const it of items) { const e = estimateSize(s, it.info); if (!e) continue; if (onlyFit && !fits(e.W, e.H)) continue; const x = tFor(it, sp); if (x == null) return null; t += x; } return t; };
  let timeBox = null;
  if (items.length) {
    const spName = (CAT.SPEEDS.find((x) => x.id === (s.speed || 'medium')) || {}).name || '';
    const val = (sp, onlyFit) => (sp === null ? X('замеряю скорость…', 'measuring…') : sp === 0 ? '—' : fmtDur(sum(sp, onlyFit) || 0));
    const nFit = items.filter((it) => { const e = estimateSize(s, it.info); return e && fits(e.W, e.H); }).length;
    const gpuVal = !nFit ? X('— не влезает', '— over the limit') : val(gpu, true) + (nFit < items.length ? X(` (${nFit} из ${items.length})`, ` (${nFit} of ${items.length})`) : '');
    const rows = [
      h('div', { class: 'gb-row' + (!s.hw || nFit < items.length ? ' cur' : '') }, h('span', {}, X('Процессором', 'On the CPU') + (spName ? ` · ${T(spName).replace(/\s*\(.*\)/, '')}` : '')), h('span', {}, val(cpu))),
      h('div', { class: 'gb-row' + (s.hw && nFit ? ' cur' : '') }, h('span', {}, X('Видеокартой', 'On the GPU')), h('span', {}, gpuVal)), // подсвечен путь, по которому файл пойдёт на самом деле
    ];
    if (items.length > 1 && cpu && items.length <= 8) rows.push(h('div', { class: 'gb-files' }, ...items.map((it) => { const e = estimateSize(s, it.info), f = e && fits(e.W, e.H) && s.hw; const t = tFor(it, f ? gpu : cpu); return h('div', { class: 'gb-row' }, h('span', { class: 'gb-fn' }, baseName(it.path)), h('span', {}, (f ? 'GPU ' : 'CPU ') + (t == null ? '…' : fmtDur(t)))); })));
    timeBox = h('div', { class: 'gb-time' }, h('div', { class: 'gb-cap' }, X(items.length > 1 ? `Примерное время (все ${items.length}):` : 'Примерное время:', items.length > 1 ? `Estimated time (all ${items.length}):` : 'Estimated time:')), ...rows,
      h('div', { class: 'gb-note' }, X('По замеру на этом компьютере; уточняется после каждой конвертации. Если в очереди идут сразу несколько файлов — каждый дольше.', 'Measured on this computer and refined after every conversion. With several files running at once each takes longer.')));
  }
  return h('div', { class: 'gpubox ' + cls, 'data-no-tr': '' }, head, h('div', { class: 'gb-lim' }, h('div', { class: 'gb-cap' }, X('Может кодировать:', 'Can encode:')), ...lim), h('div', { class: 'gb-status' }, status), timeBox);
}

function renderListHead() { if (S.mode !== 'queue') $('listActions').replaceChildren(...listButtons()); }

// ───────────────────────── общий выключатель звука ─────────────────────────
// Видно всегда, в шапке. При запуске звук выключен: ни просмотр, ни плеер, ни NDI не выдают звук, пока его не включат.
function setSound(on) {
  S.sound = !!on;
  VU.sound(S.sound); vid.muted = vid.muted; // выключатель — на выходе звука; без WebAudio — запасной путь через muted
  const b = $('soundBtn');
  b.classList.toggle('on', S.sound);
  b.querySelector('.ico').innerHTML = ICONS[S.sound ? 'vol' : 'mute'];
  updMuteIcon();
  $('soundLabel').textContent = S.sound ? 'Звук: вкл' : 'Звук: выкл';
  b.title = S.sound ? 'Звук включён — идёт в колонки и в NDI. Нажмите, чтобы выключить' : 'Звук выключен — в зал ничего не идёт. Нажмите, чтобы включить';
  out('sound', { on: S.sound });
}

// ───────────────────────── проект ─────────────────────────
// Проект (.vlp) — всё, что открыто во всех разделах: файлы, их настройки, обрезка, галочки, картинки, склейка, плейлисты.
const PROJ = { file: '', name: '' };
function takeProp(list, path) { const i = list.findIndex((x) => x && x.path === path && !x._used); if (i < 0) return null; list[i]._used = true; return list[i]; }
function projectData() {
  const p = S.player;
  return {
    app: 'VLP', kind: 'project', version: 1, appVersion: vNum(APP_VER).join('.'), saved: new Date().toISOString(), mode: S.mode,
    convert: { group: S.convert.group, items: S.convert.items.map((it) => ({ path: it.path, settings: it.settings, trim: it.trim, outName: it.outName, checked: it.checked !== false })) },
    slides: { outName: S.slides.outName, cfg: S.slides.cfg, settings: S.slides.settings, items: S.slides.items.map((it) => ({ path: it.path, duration: it.duration || 0 })) },
    merge: { outName: S.merge.outName, cfg: S.merge.cfg, settings: S.merge.settings, items: S.merge.items.map((it) => ({ path: it.path, trim: it.trim, stillDur: it.stillDur })) },
    player: { cur: Math.max(0, p.lists.findIndex((L) => L.id === p.cur)), loop: p.loop, auto: p.auto, gap: p.gap,
      lists: p.lists.map((L) => ({ name: L.name, items: L.items.map((it) => ({ path: it.path, trim: it.trim })) })) },
  };
}
const projectEmpty = () => !S.convert.items.length && !S.slides.items.length && !S.merge.items.length && S.player.lists.every((L) => !L.items.length);
async function saveProject(as) {
  if (projectEmpty()) { toast('Проект пуст — нечего сохранять', 'err'); return; }
  const r = await api.projectSave(projectData(), PROJ.name || 'Проект VLP', as ? '' : PROJ.file);
  if (r && r.ok) { PROJ.file = r.file; PROJ.name = r.name; updProjBtn(); toast('Проект сохранён: ' + baseName(r.file), 'ok'); }
  else if (r && r.error) toast('Не удалось сохранить проект: ' + r.error, 'err');
}
// всё очистить: списки, настройки разделов, плейлисты. Очередь конвертации и видеовыход не трогаются.
function clearProject() {
  const p = S.player;
  if (p.live) stopPlay();
  S.convert.items = []; S.convert.sel = null; S.convert.group = true;
  Object.assign(S.slides, { items: [], sel: null, outName: 'Слайдшоу', settings: null, cfg: clone(S_DEF.slides) });
  Object.assign(S.merge, { items: [], sel: null, outName: 'Склейка', settings: null, cfg: clone(S_DEF.merge) });
  p.lists = [{ id: 'pl' + uid(), name: 'Плейлист 1', items: [], sel: null }]; p.cur = p.lists[0].id; p.live = null; p.liveIdx = -1;
  PROJ.file = ''; PROJ.name = ''; updProjBtn();
  V.clear(); renderList(); renderSettings();
}
function newProject() {
  if (projectEmpty()) { clearProject(); toast('Новый проект'); return; }
  modal((box, close) => box.append(h('h2', {}, 'Сбросить проект?'),
    h('p', {}, 'Все списки во всех разделах (конвертация, из картинок, склейка, плейлисты) очистятся, настройки вернутся к заводским. Файлы на диске не удаляются. Очередь конвертации продолжит работу.'),
    h('div', { style: { display: 'flex', gap: '8px', justifyContent: 'flex-end', marginTop: '12px' } },
      h('button', { class: 'btn ghost', onclick: close }, 'Отмена'),
      h('button', { class: 'btn', onclick: async () => { close(); await saveProject(false); if (PROJ.file) { clearProject(); toast('Проект сохранён и сброшен', 'ok'); } } }, 'Сохранить и сбросить'),
      h('button', { class: 'btn danger', onclick: () => { close(); clearProject(); toast('Проект сброшен'); } }, 'Сбросить'))));
}
async function openProjectFile(r) {
  if (!r) return;
  if (!r.ok) { toast('Не удалось открыть проект' + (r.error ? ': ' + r.error : ''), 'err'); return; }
  const d = r.data, keep = (x) => x && x.path && !x.missing;
  clearProject();
  PROJ.file = r.file; PROJ.name = r.name; updProjBtn();
  const cv = (d.convert && d.convert.items || []).filter(keep);
  if (d.convert && d.convert.group != null) S.convert.group = !!d.convert.group;
  if (cv.length) await addPaths(cv.map((x) => x.path), 'convert', { props: cv });
  if (d.slides) {
    const sl = (d.slides.items || []).filter(keep);
    if (sl.length) await addImages(sl.map((x) => x.path));
    S.slides.items.forEach((it, i) => { if (sl[i]) it.duration = sl[i].duration || 0; });
    if (d.slides.cfg) S.slides.cfg = Object.assign(clone(S_DEF.slides), d.slides.cfg);
    if (d.slides.settings) S.slides.settings = fixSettings(Object.assign(defaultSettings(), d.slides.settings));
    if (d.slides.outName) S.slides.outName = d.slides.outName;
  }
  if (d.merge) {
    const mg = (d.merge.items || []).filter(keep);
    if (mg.length) await addPaths(mg.map((x) => x.path), 'merge', { props: mg });
    if (d.merge.cfg) S.merge.cfg = Object.assign(clone(S_DEF.merge), d.merge.cfg);
    if (d.merge.settings) S.merge.settings = fixSettings(Object.assign(defaultSettings(), d.merge.settings));
    if (d.merge.outName) S.merge.outName = d.merge.outName;
  }
  const p = S.player;
  if (d.player && Array.isArray(d.player.lists) && d.player.lists.length) {
    if (d.player.loop) p.loop = d.player.loop; if (d.player.auto != null) p.auto = !!d.player.auto; if (d.player.gap != null) p.gap = +d.player.gap || 0;
    p.lists = d.player.lists.map((L, i) => ({ id: 'pl' + uid(), name: L.name || `Плейлист ${i + 1}`, items: [], sel: null }));
    p.cur = (p.lists[d.player.cur] || p.lists[0]).id;
    for (let i = 0; i < p.lists.length; i++) {
      const its = (d.player.lists[i].items || []).filter(keep);
      if (its.length) await addPaths(its.map((x) => x.path), 'player', { autoplay: false, list: p.lists[i], props: its });
    }
  }
  setMode(['convert', 'slides', 'merge', 'player'].includes(d.mode) ? d.mode : 'convert');
  renderList(); renderSettings();
  toast(`Открыт проект «${r.name}»` + (r.missing ? `, не найдено файлов: ${r.missing}` : ''), r.missing ? 'err' : 'ok', r.missing ? 7000 : 3500);
}
async function openProject() { await openProjectFile(await api.projectOpen()); }
function updProjBtn() { $('projName').textContent = PROJ.name || (I18N.lang === 'en' ? 'Project' : 'Проект'); // имя проекта не переводим, слово «Проект» — переводим
  $('projBtn').title = PROJ.file ? 'Проект: ' + PROJ.file : 'Проект: сохранить, открыть, сбросить'; }
function renderProjMenu() {
  const m = $('projMenu');
  const it = (t, k, fn, cls) => h('button', { class: 'pm-item' + (cls ? ' ' + cls : ''), onclick: () => { m.hidden = true; fn(); } }, h('span', {}, t), k ? h('kbd', {}, k) : null);
  const mod = PLATFORM === 'darwin' ? '⌘' : 'Ctrl+';
  m.replaceChildren(h('h4', {}, PROJ.name ? 'Проект «' + PROJ.name + '»' : 'Проект'),
    it('Сохранить проект', mod + 'S', () => saveProject(false)),
    it('Сохранить как…', mod + '⇧S', () => saveProject(true)),
    it('Открыть проект…', mod + 'O', openProject),
    h('div', { class: 'pm-sep' }),
    it('Новый проект (сброс)', '', newProject, 'danger'));
}

function playerPanel() {
  const p = S.player;
  const playing = liveItem(), Lv = liveList();
  const ib = (icon, title, onclick, extra = {}) => { const b = h('button', Object.assign({ class: 'cbtn ic', title, onclick }, extra)); b.innerHTML = ICONS[icon]; return b; };
  const playBtn = ib(vid.paused || !playing ? 'play' : 'pause', 'Пуск / пауза (пробел)', () => { if (!p.live) playIndex(Math.max(0, p.items.findIndex((x) => x.id === p.sel))); else V.toggle(); });
  playBtn.classList.add('main');
  return h('div', {},
    h('div', { class: 'dim', style: { marginBottom: '2px', textAlign: 'center', whiteSpace: 'nowrap', overflow: 'hidden', textOverflow: 'ellipsis' } },
      playing ? `▶ ${Lv && Lv.id !== p.cur ? Lv.name + ' · ' : ''}${p.liveIdx + 1}. ${baseName(playing.path)}` : 'Двойной клик по ролику — запустить'),
    h('div', { class: 'ctrl-row' },
      ib('prev', 'Предыдущий ролик (P)', () => stepTrack(-1)),
      playBtn,
      ib('stop', 'Стоп — остановить, в начало, выход гаснет (S)', stopPlay, { disabled: !playing }),
      ib('next', 'Следующий ролик (N)', () => stepTrack(1))),
    h('div', { class: 'player-opts' },
      field('Повтор', sel(p.loop, [{ v: 'off', t: 'Без повтора' }, { v: 'one', t: 'Повтор ролика' }, { v: 'all', t: 'Повтор плейлиста' }], (v) => { p.loop = v; store.set('player', { loop: p.loop, auto: p.auto, gap: p.gap }); applyLoop(); })),
      field('После ролика', sel(p.auto ? 'next' : 'stop', [{ v: 'next', t: 'Следующий' }, { v: 'stop', t: 'Стоп' }], (v) => { p.auto = v === 'next'; store.set('player', { loop: p.loop, auto: p.auto, gap: p.gap }); preloadNext(); })),
      field('Пауза между, с', numIn(p.gap, (n) => { p.gap = Math.max(0, n); store.set('player', { loop: p.loop, auto: p.auto, gap: p.gap }); preloadNext(); }, { min: 0, step: 0.5 })),
      field('Плейлист', h('div', { class: 'row2', style: { gap: '6px' } },
        h('button', { class: 'btn ghost', title: 'Сохранить открытый плейлист в файл .m3u8 (откроется и в VLC)', onclick: savePlaylist }, 'Сохранить…'),
        h('button', { class: 'btn ghost', title: 'Открыть плейлист из файла .m3u8 / .m3u — новой вкладкой', onclick: openPlaylists }, 'Открыть…'))),
      field('Выход', h('button', { class: 'btn ' + (S.out.open || S.ndi.on ? 'live-ok' : ''), onclick: (e) => { e.stopPropagation(); $('outMenu').hidden = false; renderOutMenu(); } }, S.out.open || S.ndi.on ? 'Выход включён…' : 'Экран / NDI…'))));
}
// Стоп: остановить и вернуть в начало; в плеере — снять «в эфире» и погасить выход (затемнение)
function stopPlay() {
  clearTimeout(gapTimer);
  if (V.kind === 'video') {
    vid.pause();
    const t0 = S.mode === 'player' ? 0 : (V.trim && V.trim.in) || 0;
    vid.currentTime = t0; out('pause', { t: t0 }); V.drawHead();
  }
  if (S.mode === 'player') {
    S.player.live = null; S.player.liveIdx = -1;
    out('black', { on: true, auto: true });
    V.clear(); // в просмотре снова заставка VLP
    renderList(); renderFoot();
  }
}
// соседний ролик: в плейлисте, который в эфире (если ничего не играет — в открытом)
function stepTrack(d) {
  const p = S.player, Lst = liveList() || curList();
  if (!Lst.items.length) return;
  const base = p.live ? p.liveIdx : Math.max(0, Lst.items.findIndex((x) => x.id === Lst.sel)) - (d > 0 ? 1 : 0);
  playIndex(base + d, Lst);
}
function playIndex(i, list, opt = {}) {
  const p = S.player, Lst = list || curList(), items = Lst.items;
  if (!items.length) return;
  i = ((i % items.length) + items.length) % items.length;
  const it = items[i];
  if (!it.info || it.error) { toast('Этот файл не воспроизводится', 'err'); return; }
  p.live = Lst.id; p.liveIdx = i; Lst.sel = it.id;
  clearTimeout(gapTimer);
  out('black', { on: S.out.black });
  // в просмотре — на шахматке, на выход — на чёрном (окно выхода заменяет прозрачный фон чёрным)
  if (it.info.isImage) V.showImage({ id: it.id, path: it.path, url: it.info.url, cfg: stillCfg(it) });
  else { V._advance = !!opt.advance; V.showVideo(it, { autoplay: true, start: 0 }); }
  renderList();
  preloadNext();
}
let gapTimer = 0;
// бесшовный повтор: ролик сам идёт по кругу (и в программе, и на выходе) — без остановки и перемотки в конце
function wantLoop() {
  if (S.mode !== 'player') return false;
  const p = S.player, L = liveList();
  return p.loop === 'one' || (p.loop === 'all' && !!L && L.items.length === 1);
}
function applyLoop() { const on = wantLoop(); if (vid.loop !== on) vid.loop = on; out('loop', { on }); preloadNext(); }
// следующий ролик плейлиста заранее открывается на выходе во второй деке — переход без паузы и чёрного кадра
function nextItem() {
  const p = S.player, L = liveList();
  if (!L || !p.auto || p.gap > 0 || wantLoop() || p.liveIdx < 0) return null;
  let n = p.liveIdx + 1;
  if (n >= L.items.length) { if (p.loop !== 'all') return null; n = 0; }
  const it = L.items[n];
  return it && it.info && !it.error && !it.info.isImage ? it : null;
}
function preloadNext() {
  if (S.mode !== 'player') return;
  const it = nextItem();
  if (!it) { out('preload', { key: '' }); return; }
  const info = it.info, ffEng = !!(info.path && FP.opt.server && !canNative(info));
  out('preload', { key: info.path, engine: ffEng ? 'ff' : 'native', url: ffEng ? '' : info.url, info: ffEng ? Object.assign({}, info) : null, rate: vid.playbackRate, loop: false });
}
function playerEnded() {
  const p = S.player;
  if (p.loop === 'one') { vid.currentTime = 0; vid.play(); return; }
  if (!p.auto) return;
  const Lst = liveList() || curList();
  const next = p.liveIdx + 1;
  if (next >= Lst.items.length && p.loop !== 'all') { out('black', { on: true, auto: true }); return; }
  clearTimeout(gapTimer);
  if (p.gap > 0) out('black', { on: true, auto: true });
  gapTimer = setTimeout(() => { out('black', { on: S.out.black }); playIndex(next, Lst, { advance: !(p.gap > 0) }); if (S.mode === 'player') renderList(); }, p.gap * 1000);
}

// ───────────────────────── очередь ─────────────────────────
function parallelLimit() { return S.parallel === 'auto' ? 64 : Number(S.parallel); }
// ── «Авто»: сколько файлов кодировать сразу, чтобы не было замедления. Каждое задание оценивается по нагрузке:
// процессор (кодек, размер кадра, распаковка исходника), сессии видеокарты (у каждого производителя свой предел)
// и оперативная память. Новое задание стартует, только если на него есть запас. Хотя бы одно идёт всегда.
const GPU_SESSIONS = { nvenc: 3, qsv: 2, amf: 2, videotoolbox: 2 };
const HEAVY = new Set(['h264', 'hevc', 'vp9', 'av1', 'prores']); // кодировщики, которые сами занимают все ядра
function jobLoad(j) {
  const sp = j.spec || {}, s = sp.settings || {}, cores = Math.max(2, (CAPS && CAPS.cpus) || 4);
  const c = codecById(s.codec || 'h264'), v = c.variants.find((x) => x.id === s.variant) || {};
  // размер кадра результата и исходника
  const info = sp.info || (sp.clips && sp.clips[0] && sp.clips[0].info) || null;
  const est = info ? estimateSize(s, info) : null;
  const W = (est && est.W) || (sp.merge && sp.merge.w) || 1920, H = (est && est.H) || (sp.merge && sp.merge.h) || 1080;
  const mp = (W * H) / 1e6, srcMp = info && info.width ? (info.width * info.height) / 1e6 : mp;
  // распаковка исходника: DXV HQ, ProRes, H.264/H.265 большого размера — заметная доля процессора
  const dec = Math.min(cores * 0.5, srcMp * (info && /prores|hevc|h264|dxv/.test(info.vcodec || '') ? 0.6 : 0.3));
  const enc = c.hw && s.hw && !v.alpha && CAPS && CAPS.hw && CAPS.hw[c.hw];
  const m = enc && CAPS.hwMax && CAPS.hwMax[c.hw];
  const gpu = enc && (!m || (W <= m.w && H <= m.h && (!m.area || W * H <= m.area))) ? enc.split('_')[1] : null;
  let cpu;
  if (gpu) cpu = 1 + dec + mp * 0.3; // видеокарта кодирует, процессор только готовит кадры
  else if (HEAVY.has(c.id)) cpu = Math.min(cores, cores * Math.min(1, mp / 2) + dec); // Full HD и больше — весь процессор
  else cpu = 1.5 + dec + mp * 0.4; // HAP, DXV, Animation, PNG, GIF — почти однопоточные
  // память: буферы кадров (у H.264/H.265 процессором — ещё и заглядывание вперёд)
  const mem = W * H * 4 * (gpu ? 10 : c.id === 'h264' || c.id === 'hevc' ? 40 : 14) + 300e6;
  return { cpu: Math.max(1, cpu), gpu, mem, W, H };
}
// можно ли запустить j рядом с уже идущими? → null или причина «почему нет»
function canStart(j, running) {
  if (!running.length) return null;
  const cores = Math.max(2, (CAPS && CAPS.cpus) || 4), memCap = ((CAPS && CAPS.mem) || 8e9) * 0.45;
  const L = jobLoad(j), cur = running.map(jobLoad);
  const cpu = cur.reduce((t, x) => t + x.cpu, 0), mem = cur.reduce((t, x) => t + x.mem, 0);
  if (L.gpu) { const n = cur.filter((x) => x.gpu === L.gpu).length; if (n >= (GPU_SESSIONS[L.gpu] || 2)) return 'gpu'; }
  if (cpu + L.cpu > cores * 1.05) return 'cpu';
  if (mem + L.mem > memCap) return 'mem';
  return null;
}
function addJob(kind, title, sub, spec) {
  const job = { id: uid(), kind, title, sub, spec: Object.assign({ kind }, spec), status: 'wait', pct: 0, info: '' };
  job.spec.id = job.id;
  S.queue.push(job);
  return job;
}
function settingsUsable(s) {
  const c = codecById(s.codec); const v = c.variants.find((x) => x.id === s.variant) || c.variants[0];
  return variantOk(v) ? '' : variantWhy(v);
}
function enqueueConvert() {
  let list = S.convert.items.filter((x) => x.checked !== false && x.info && !x.error);
  const bad = list.filter((x) => settingsUsable(x.settings));
  if (bad.length) { toast(`Не поставлены в очередь (формат недоступен): ${bad.map((b) => baseName(b.path)).join(', ')}. ${settingsUsable(bad[0].settings)}`, 'err', 10000); list = list.filter((x) => !bad.includes(x)); }
  for (const it of list) {
    addJob('convert', `${it.outName}.${outExt(it.settings)}`, `${baseName(it.path)} → ${settingsLabel(it.settings)}${trimInfo(it) ? ' · ' + trimInfo(it) : ''}`, {
      input: it.path, info: it.info, trim: clone(it.trim), settings: clone(it.settings), outFolder: it.settings.output.folder, outName: it.outName,
    });
  }
  afterEnqueue(list.length);
}
function slidesSpec(st) {
  return { images: st.items.map((x) => ({ path: x.path, duration: x.duration || 0 })), slide: clone(st.cfg), settings: clone(st.settings) };
}
function slidesDuration() {
  const st = S.slides, c = st.cfg;
  if (c.mode === 'sequence') return st.items.length / c.fps;
  const d = st.items.map((x) => x.duration || c.duration);
  let tot = d.reduce((a, b) => a + b, 0);
  if (c.transition.enabled && d.length > 1) tot -= (d.length - 1) * Math.min(c.transition.duration, Math.min(...d) / 2);
  return tot;
}
function enqueueSlides() {
  const st = S.slides;
  if (settingsUsable(st.settings)) { toast(settingsUsable(st.settings), 'err', 9000); return; }
  if (st.cfg.audio.path) st.cfg.audio = Object.assign({}, st.cfg.audio);
  addJob('slideshow', `${st.outName}.${outExt(st.settings)}`, `${st.items.length} картинок · ${st.cfg.w}×${st.cfg.h} · ${settingsLabel(st.settings)}`,
    Object.assign(slidesSpec(st), { outFolder: st.settings.output.folder, outName: st.outName }));
  afterEnqueue(1);
}
function mergeSpec() {
  const st = S.merge;
  const d = mergeDims();
  return { clips: st.items.filter((x) => x.info && !x.error).map((x) => ({ input: x.path, info: x.info, trim: clone(x.trim) })), merge: Object.assign(clone(st.cfg), d), settings: clone(st.settings) };
}
function enqueueMerge() {
  const st = S.merge;
  if (settingsUsable(st.settings)) { toast(settingsUsable(st.settings), 'err', 9000); return; }
  const spec = mergeSpec();
  addJob('merge', `${st.outName}.${outExt(st.settings)}`, `${spec.clips.length} роликов → один · ${settingsLabel(st.settings)}`, Object.assign(spec, { outFolder: st.settings.output.folder, outName: st.outName }));
  afterEnqueue(1);
}
function afterEnqueue(n) {
  if (!n) return;
  toast(`Добавлено в очередь: ${n}`, 'ok', 2500);
  pump(); renderQueue();
}
function pump() {
  if (!S.running) return;
  let running = S.queue.filter((j) => j.status === 'run').length;
  const lim = parallelLimit();
  S.parWhy = null;
  for (const j of S.queue) {
    if (running >= lim) break;
    if (j.status !== 'wait') continue;
    if (S.parallel === 'auto') { const why = canStart(j, S.queue.filter((x) => x.status === 'run')); if (why) { S.parWhy = why; break; } } // запас кончился — ждём (порядок очереди сохраняется)
    j.status = 'run'; j.pct = 0; j.started = Date.now(); j.solo = running === 0; running++;
    if (running > 1) for (const x of S.queue) if (x.status === 'run') x.solo = false; // шло не одно — скорость не запоминаем
    api.startJob(j.spec);
  }
  renderQueue();
}
api.onJobStarted((d) => { const j = S.queue.find((x) => x.id === d.id); if (!j) return; j.output = d.output; j.warnings = d.warnings; j.command = d.command; j.dims = `${d.width}×${d.height}`; j.W = d.width; j.H = d.height; j.outDur = d.duration; renderQueue(); });
api.onJobProgress((d) => {
  const j = S.queue.find((x) => x.id === d.id); if (!j) return;
  j.pct = d.pct; j.info = `${Math.round(d.pct * 100)}%  ·  ${d.fps ? d.fps.toFixed(0) + ' к/с' : ''}  ${d.speed && d.speed !== 'N/A' ? '· ' + d.speed : ''}`; j.eta = d.eta;
  updateJobRow(j);
});
api.onJobDone((d) => {
  const j = S.queue.find((x) => x.id === d.id); if (!j) return;
  j.finished = Date.now();
  if (d.ok) {
    j.status = 'done'; j.pct = 1; j.output = d.output; j.size = d.size; learnSpeed(j);
    // готовый ролик сразу в плеер (кроме PNG-кадров и GIF)
    if (j.output && !/PNG$|\.gif$/i.test(j.output) && !S.player.items.some((x) => x.path === j.output)) addPaths([j.output], 'player', { autoplay: false }).then(() => { if (S.mode === 'player') renderList(); });
  }
  else if (d.canceled) { j.status = 'canceled'; }
  else { j.status = 'error'; j.error = d.error; j.explain = d.explain || null; const ex = j.explain && j.explain[window.I18N && I18N.lang === 'en' ? 'en' : 'ru']; toast(`${j.title}: ${ex ? ex.title : T('ошибка')}`, 'err', 7000); }
  pump(); renderQueue();
  if (!S.queue.some((x) => x.status === 'run' || x.status === 'wait')) {
    const ok = S.queue.filter((x) => x.status === 'done' && x.finished > Date.now() - 864e5).length;
    if (d.ok) { toast(`Готово ✓ ${j.title}`, 'ok'); try { new Notification('VLP', { body: T('Очередь завершена') }); } catch { /* */ } }
    void ok;
  }
});
// ошибка задания: что случилось, что сделать, и «Подробности» — исходный текст ffmpeg
function errBlock(j) {
  const en = window.I18N && I18N.lang === 'en', ex = j.explain && j.explain[en ? 'en' : 'ru'];
  if (!ex) return h('div', { class: 'err' }, j.error);
  const det = h('pre', { class: 'err-raw', hidden: true }, (j.explain.key ? j.explain.key + '\n\n' : '') + (j.explain.raw || j.error || ''));
  return h('div', { class: 'errx', 'data-no-tr': '' },
    h('div', { class: 'errx-t' }, '✕ ' + ex.title),
    ex.hint ? h('div', { class: 'errx-h' }, (en ? 'What to do: ' : 'Что сделать: ') + ex.hint) : null,
    h('div', { class: 'errx-btns' },
      h('a', { href: '#', onclick: (e) => { e.preventDefault(); det.hidden = !det.hidden; e.target.textContent = det.hidden ? (en ? 'Details' : 'Подробности') : (en ? 'Hide details' : 'Скрыть подробности'); } }, en ? 'Details' : 'Подробности'),
      h('a', { href: '#', onclick: (e) => { e.preventDefault(); try { navigator.clipboard.writeText(`${ex.title}\n${ex.hint || ''}\n\n${j.command || ''}\n\n${j.explain.raw || j.error || ''}`); toast(en ? 'Copied' : 'Скопировано', 'ok'); } catch { /* */ } } }, en ? 'Copy for the developer' : 'Скопировать для разработчика')),
    det);
}
function renderQueue() {
  const wait = S.queue.filter((j) => j.status === 'wait' || j.status === 'run').length;
  $('qBadge').hidden = !wait; $('qBadge').textContent = wait;
  if (S.mode !== 'queue') return;
  const body = $('queueBody');
  body.replaceChildren();
  if (!S.queue.length) { body.append(h('div', { class: 'empty-note' }, 'Очередь пуста. Добавьте файлы в «Конвертации», «Из картинок» или «Склейке» и нажмите «В очередь».')); }
  S.queue.forEach((j) => body.append(jobRow(j)));
  const done = S.queue.filter((j) => j.status === 'done').length;
  const runN = S.queue.filter((j) => j.status === 'run').length, waitN = S.queue.filter((j) => j.status === 'wait').length;
  const WHY = { cpu: ['процессор занят полностью — ещё один файл только замедлит оба', 'the CPU is fully busy — another file would only slow both down'], gpu: ['у видеокарты кончились сессии кодирования', 'the GPU has no free encoding sessions'], mem: ['не хватит оперативной памяти на ещё один файл', 'not enough memory for another file'] };
  const en = window.I18N && I18N.lang === 'en';
  const par = S.parallel === 'auto' && S.running && runN ? (en ? ` · running ${runN} at once` : ` · одновременно ${runN}`) + (waitN && S.parWhy ? (en ? ` — not more: ${WHY[S.parWhy][1]}` : ` — не больше: ${WHY[S.parWhy][0]}`) : '') : '';
  $('qSummary').textContent = (en ? `done ${done} of ${S.queue.length}` : `готово ${done} из ${S.queue.length}`) + par + (S.running ? '' : en ? ' · queue paused' : ' · очередь на паузе');
  $('qSummary').setAttribute('data-no-tr', '');
  $('qToggle').textContent = S.running ? '⏸ Пауза очереди' : '▶ Продолжить';
}
function jobRow(j) {
  const ST = { wait: ['Ждёт', 'st-wait'], run: ['В работе', 'st-run'], done: ['Готово', 'st-done'], error: ['Ошибка', 'st-err'], canceled: ['Остановлено', 'st-stop'] };
  const [label, cls] = ST[j.status];
  const el = h('div', { class: 'job ' + j.status, id: 'job_' + j.id, title: j.status === 'done' ? 'Двойной клик — показать файл в папке' : null,
    ondblclick: () => { if (j.status === 'done') api.showItem(j.output); } },
    h('div', { style: { minWidth: 0 } }, h('div', { class: 'nm' }, j.title), h('div', { class: 'sub' }, j.sub + (j.dims ? ' · ' + j.dims : '')),
      j.warnings && j.warnings.length ? h('div', { class: 'warn' }, j.warnings.join(' ')) : null,
      j.error ? errBlock(j) : null),
    h('div', {}, h('div', { class: 'bar' }, h('div', { style: { width: Math.round((j.pct || 0) * 100) + '%' } })),
      h('div', { class: 'pinfo' }, h('span', { class: 'pi' }, j.status === 'run' ? j.info || 'запуск…' : j.status === 'done' ? `${fmtSize(j.size || 0)} · ${fmtTime((j.finished - j.started) / 1000, false)} · в плеере` : ''),
        h('span', { class: 'eta' }, j.status === 'run' && j.eta != null ? 'осталось ' + fmtTime(j.eta, false) : ''))),
    h('div', { class: 'acts' },
      h('span', { class: 'stpill ' + cls }, label),
      j.status === 'run' || j.status === 'wait' ? h('button', { class: 'xbtn', title: j.status === 'run' ? 'Остановить' : 'Убрать из очереди', onclick: () => { if (j.status === 'run') api.cancelJob(j.id); else { S.queue.splice(S.queue.indexOf(j), 1); renderQueue(); } } }, '✕') : null,
      j.status === 'error' || j.status === 'canceled' ? h('button', { class: 'xbtn', title: 'Повторить', onclick: () => { j.status = 'wait'; j.error = null; j.explain = null; j.pct = 0; pump(); } }, '↻') : null));
  return el;
}
function updateJobRow(j) {
  const el = document.getElementById('job_' + j.id);
  if (!el) return;
  el.querySelector('.bar > div').style.width = Math.round(j.pct * 100) + '%';
  el.querySelector('.pi').textContent = j.info;
  el.querySelector('.eta').textContent = j.eta != null ? 'осталось ' + fmtTime(j.eta, false) : '';
}
$('qToggle').onclick = () => { S.running = !S.running; pump(); renderQueue(); };
$('qClear').onclick = () => { S.queue = S.queue.filter((j) => j.status === 'wait' || j.status === 'run'); renderQueue(); };

// ───────────────────────── предпросмотр слайдшоу/склейки ─────────────────────────
async function previewSlides() {
  const st = S.slides;
  $('stageBusy').hidden = false; $('busyText').textContent = 'Собираю предпросмотр…';
  const off = api.onPreviewProgress((p) => { $('busyText').textContent = `Собираю предпросмотр… ${Math.round(p.pct * 100)}%`; });
  const r = await api.renderPreview(Object.assign({ kind: 'slideshow' }, slidesSpec(st)));
  off(); $('stageBusy').hidden = true;
  if (!r.ok) { toast('Предпросмотр не получился: ' + r.error, 'err', 9000); return; }
  V.playUrl(r.url, 'Предпросмотр слайдшоу');
}
async function previewMerge() {
  $('stageBusy').hidden = false; $('busyText').textContent = 'Собираю предпросмотр склейки…';
  const off = api.onPreviewProgress((p) => { $('busyText').textContent = `Собираю предпросмотр… ${Math.round(p.pct * 100)}%`; });
  const r = await api.renderPreview(Object.assign({ kind: 'merge' }, mergeSpec()));
  off(); $('stageBusy').hidden = true;
  if (!r.ok) { toast('Предпросмотр не получился: ' + r.error, 'err', 9000); return; }
  V.playUrl(r.url, 'Предпросмотр склейки');
}

// ───────────────────────── режимы ─────────────────────────
function setMode(m) {
  if (S.mode === m) return;
  S.mode = m;
  document.body.className = document.body.className.replace(/mode-\w+/, 'mode-' + m);
  document.querySelectorAll('#tabs button').forEach((b) => b.classList.toggle('on', b.dataset.mode === m));
  if (m === 'queue') { renderQueue(); return; }
  if (m !== 'player' && S.player.live) { vid.pause(); }
  renderList(); renderSettings();
  const st = cur();
  if (st.sel) {
    if (m === 'player' && liveItem()) V.showVideo(liveItem(), { autoplay: false, start: vid.currentTime });
    else if (m === 'player') V.clear();
    else selectItem(st.sel, true);
  } else V.clear();
  renderFoot();
}
document.querySelectorAll('#tabs button').forEach((b) => { b.onclick = () => setMode(b.dataset.mode); });

// ───────────────────────── перетаскивание файлов в окно ─────────────────────────
let dragDepth = 0;
const isFileDrag = (e) => e.dataTransfer && [...e.dataTransfer.types].includes('Files');
window.addEventListener('dragenter', (e) => { if (!isFileDrag(e)) return; dragDepth++; $('dropzone').hidden = false; });
window.addEventListener('dragleave', (e) => { if (!isFileDrag(e)) return; dragDepth = Math.max(0, dragDepth - 1); if (!dragDepth) $('dropzone').hidden = true; });
window.addEventListener('dragover', (e) => { if (isFileDrag(e)) e.preventDefault(); });
window.addEventListener('drop', (e) => {
  if (!isFileDrag(e)) return;
  e.preventDefault(); dragDepth = 0; $('dropzone').hidden = true;
  const paths = [...e.dataTransfer.files].map((f) => api.pathOf(f)).filter(Boolean);
  addPaths(paths);
});

// ───────────────────────── клавиши ─────────────────────────
window.addEventListener('keydown', (e) => {
  if (e.key === 'Escape' && !$('modal').hidden && e.target.matches('input, select, textarea')) { $('modal').hidden = true; return; }
  if ((e.ctrlKey || e.metaKey) && e.shiftKey && e.code === 'KeyD') { e.preventDefault(); if (S.out.open) { closeOut(); toast('Выход выключен (Ctrl+Shift+D)'); } return; }
  if ((e.ctrlKey || e.metaKey) && !e.altKey && (e.code === 'KeyS' || e.code === 'KeyO')) { e.preventDefault(); if (e.code === 'KeyO') openProject(); else saveProject(e.shiftKey); return; }
  if (e.target.matches('input, select, textarea')) return;
  const k = e.key.toLowerCase();
  if (e.key === ' ') { e.preventDefault(); V.toggle(); }
  else if (e.key === 'ArrowLeft') { e.preventDefault(); e.shiftKey ? V.seek(vid.currentTime - 1) : V.step(-1); }
  else if (e.key === 'ArrowRight') { e.preventDefault(); e.shiftKey ? V.seek(vid.currentTime + 1) : V.step(1); }
  else if (e.key === 'Home') V.seek(V.trim ? V.trim.in || 0 : 0);
  else if (e.key === 'End') V.seek(V.trim && V.trim.out != null ? V.trim.out : V.duration);
  else if (k === 'i' || k === 'ш') setIn();
  else if (k === 'o' || k === 'щ') setOut();
  else if (k === 'a' || k === 'ф') setA();
  else if (k === 'b' || k === 'и') setB();
  else if (k === 'x' || k === 'ч') doCut();
  else if (k === 'f' || k === 'а') toggleBig();
  else if (k === 's' || k === 'ы') stopPlay();
  else if (e.key === 'Enter' && e.altKey) $('bFull').click();
  else if (k === 'c' || k === 'с') { if (S.mode === 'convert') toggleCrop(); }
  else if (e.key === 'Escape' && !$('modal').hidden) { $('modal').hidden = true; }
  else if (e.key === 'Escape' && !$('outMenu').hidden) { $('outMenu').hidden = true; }
  else if (e.key === 'Escape') { if (cropOnNow() && CROP.drag) { CROP.drag = null; } else if (S.big) toggleBig(false); }
  else if (e.key === 'F11') api.toggleFullscreen();
  else if (e.key === 'F1') { e.preventDefault(); openHelp(); }
  else if (e.key === 'Delete' || e.key === 'Backspace') { const st = cur(); if (st && st.sel) removeItem(st.sel); }
  else if (S.mode === 'player' && e.key === 'Enter') { const p = S.player; playIndex(p.items.findIndex((x) => x.id === p.sel)); }
  else if (S.mode === 'player' && (e.key === 'PageDown' || k === 'n')) stepTrack(1);
  else if (S.mode === 'player' && (e.key === 'PageUp' || k === 'p')) stepTrack(-1);
});

// ───────────────────────── обновление (как в «Генераторе масок») ─────────────────────────
// Проверка последнего выпуска на GitHub: при запуске, каждые 15 минут и при возврате в окно (не чаще раза в 2 минуты).
// Кнопка «⟳ версия» мигает, если вышла новая. Обновить: программа скачивает выпуск (проверка SHA-256), ставит и перезапускается.
const UPD_REPO = 'slavahoh1976-ops/nalley';
let APP_VER = '0.0.0', updInfo = null, updLast = 0, updBusy = false, updAsked = false;
const vNum = (v) => String(v || '').replace(/^v/i, '').split(/[.\s]/).slice(0, 3).map((x) => parseInt(x, 10) || 0);
const newer = (a, b) => { const x = vNum(a), y = vNum(b); for (let i = 0; i < 3; i++) if ((x[i] || 0) !== (y[i] || 0)) return (x[i] || 0) > (y[i] || 0); return false; };
function verUi() {
  const b = $('verBtn');
  $('verNo').textContent = vNum(APP_VER).join('.');
  b.classList.toggle('has-upd', !!updInfo);
  b.title = updInfo ? `Доступна версия ${updInfo.ver} — нажмите, чтобы обновить${updInfo.notes ? '\n' + updInfo.notes : ''}` : `VLP ${vNum(APP_VER).join('.')} — нажмите, чтобы проверить обновления`;
}
async function fetchUpd() {
  let j;
  if (api.latestRelease) {
    const r = await api.latestRelease();
    if (r.error) throw new Error('нет связи с GitHub (' + r.error + ')');
    if (r.status !== 200 || !r.json) throw new Error(r.status === 404 ? 'выпусков пока нет' : 'GitHub ответил ' + r.status);
    j = r.json;
  } else {
    const r = await fetch(`https://api.github.com/repos/${UPD_REPO}/releases/latest`, { headers: { Accept: 'application/vnd.github+json' }, cache: 'no-store' });
    if (!r.ok) throw new Error(r.status === 404 ? 'выпусков пока нет' : 'GitHub ответил ' + r.status);
    j = await r.json();
  }
  const ver = String(j.tag_name || '').replace(/^v/i, '');
  if (!newer(ver, APP_VER)) return null;
  const kind = api.updateKind ? await api.updateKind() : 'web';
  const pick = (re) => (j.assets || []).find((a) => re.test(a.name));
  const a = kind === 'setup' ? pick(/-Windows-Setup\.exe$/i)
    : kind === 'portable' ? pick(/-Windows-Portable\.zip$/i)
      : kind === 'mac-arm' ? pick(/-Mac-AppleSilicon\.zip$/i) || pick(/-Mac-AppleSilicon\.dmg$/i)
        : kind === 'mac-intel' ? pick(/-Mac-Mojave-Intel\.zip$/i) || pick(/-Mac-Mojave-Intel\.dmg$/i) : null;
  const notes = String(j.body || '').split('\n').map((x) => x.trim()).filter((x) => x && !/^\||^На Mac|^\*\*/.test(x)).slice(0, 6).join('\n').slice(0, 600);
  return { ver, kind, notes, url: a ? a.browser_download_url : j.html_url, name: a ? a.name : '', sha256: a && /^sha256:/.test(a.digest || '') ? a.digest.slice(7) : '', page: j.html_url };
}
async function pollUpdate(force, startup) {
  if (updBusy || (!force && Date.now() - updLast < 12e4)) return;
  updLast = Date.now();
  try { updInfo = await fetchUpd(); } catch { return; }
  verUi();
  const busy = S.queue.some((j) => j.status === 'run');
  // предлагаем сразу, как только нашлась новая версия — и при запуске, и во время работы (раз на каждую версию; «Позже» — до завтра)
  if (updInfo && !busy && updAsked !== updInfo.ver && store.get('updLater', '') !== updInfo.ver + '|' + new Date().toDateString()) { updAsked = updInfo.ver; askUpdate(); }
}
function askUpdate() {
  const u = updInfo; if (!u) return;
  const busy = S.queue.filter((j) => j.status === 'run' || j.status === 'wait').length;
  const how = u.kind === 'web' ? 'Откроется страница выпуска на GitHub.'
    : /\.dmg$/i.test(u.name) ? 'Новая версия скачается и откроется — перетащите VLP в «Программы».'
      : 'VLP скачает новую версию, установит её и перезапустится.';
  modal((box, close) => {
    box.append(h('h2', {}, `Доступна версия ${u.ver}`),
      h('p', {}, `У вас ${vNum(APP_VER).join('.')}.`),
      u.notes ? h('pre', {}, u.notes) : null,
      h('p', {}, how),
      busy ? h('p', { class: 'warn', style: { color: 'var(--amber)' } }, `Сейчас в очереди ${busy} — конвертация остановится, недоделанные файлы удалятся.`) : null,
      h('div', { style: { display: 'flex', gap: '8px', justifyContent: 'flex-end', marginTop: '12px' } },
        h('button', { class: 'btn ghost', onclick: () => { store.set('updLater', u.ver + '|' + new Date().toDateString()); close(); } }, 'Позже'),
        h('button', { class: 'btn', onclick: () => { close(); runUpdate(); } }, 'Обновить')));
  });
}
async function checkUpdate() {
  updLast = 0;
  toast('Проверяю обновления…', '', 1500);
  try { updInfo = await fetchUpd(); } catch (e) { toast('Не удалось проверить обновления: ' + (e && e.message || e), 'err'); return; }
  verUi();
  if (!updInfo) { toast(`Установлена последняя версия — ${vNum(APP_VER).join('.')}`, 'ok'); return; }
  askUpdate();
}
async function runUpdate() {
  const u = updInfo; if (!u || updBusy) return;
  if (!api.update || !u.name) {
    modal((box) => box.append(h('h2', {}, `Версия ${u.ver}`), h('p', {}, 'Скачайте её со страницы выпуска:'), h('a', { href: u.page, target: '_blank', rel: 'noopener', style: { color: 'var(--acc)' } }, u.page)));
    return;
  }
  updBusy = true;
  const b = $('verBtn'), say = (t) => { $('verNo').textContent = t; };
  b.disabled = true; b.classList.remove('has-upd');
  const off = api.onUpdateProgress((p) => say(p >= 0 ? `Скачиваю… ${Math.round(p * 100)}%` : 'Скачиваю…'));
  try {
    const res = await api.update({ url: u.url, name: u.name, sha256: u.sha256 });
    off();
    if (res === 'mac-dmg') say('Открыт DMG — перетащите в «Программы»');
    else if (res === 'mac-manual' || res === 'portable-manual') {
      updBusy = false; b.disabled = false; verUi();
      toast(res === 'mac-manual' ? 'Новая версия открыта в Finder — перетащите её в «Программы» с заменой.' : 'Нет прав на папку программы — новая версия открыта в Проводнике, скопируйте её на место старой.', '', 12000);
    } else say('Устанавливаю, VLP перезапустится…');
  } catch (e) { off(); updBusy = false; b.disabled = false; verUi(); toast('Обновление не удалось: ' + (e && e.message || e), 'err', 10000); }
}
$('verBtn').onclick = () => (updInfo ? askUpdate() : checkUpdate());

// ───────────────────────── настройки программы ─────────────────────────
$('gearBtn').onclick = () => modal((box, close) => {
  const rows = [];
  for (const c of CAT.CODECS) for (const v of c.variants) if (variantShown(c, v)) rows.push(h('tr', {}, h('td', {}, c.name), h('td', {}, v.name), h('td', { class: variantOk(v) ? 'ok' : 'no' }, variantOk(v) ? 'есть' : 'нет')));
  box.append(h('h2', {}, 'Настройки'),
    h('div', {}, CAPS.ok ? h('span', {}, 'ffmpeg ', h('b', {}, CAPS.version), h('div', { class: 'dim', style: { fontSize: '12px', wordBreak: 'break-all' } }, CAPS.ffmpeg)) : h('span', { class: 'no' }, CAPS.error)),
    h('div', { style: { margin: '6px 0' } }, 'Видеокарта для H.264/H.265: ', h('b', {}, Object.values(CAPS.hw).join(', ') || 'не найдена (кодирование процессором)')),
    h('div', { class: 'row', style: { display: 'flex', gap: '8px', margin: '10px 0' } },
      h('button', { class: 'btn', onclick: async () => { const f = await api.chooseFolder(T('Папка, где лежит ffmpeg')); if (!f) return; await api.setCfg({ ffmpegDir: f }); CAPS = await api.recheck(); close(); toast(CAPS.ok ? 'ffmpeg подключён: ' + CAPS.version : CAPS.error, CAPS.ok ? 'ok' : 'err'); renderSettings(); } }, 'Указать свой ffmpeg…'),
      h('button', { class: 'btn ghost', onclick: () => { close(); checkUpdate(); } }, '⟳ Проверить обновления'),
      h('button', { class: 'btn ghost', onclick: async () => { await api.setCfg({ ffmpegDir: '' }); CAPS = await api.recheck(); close(); renderSettings(); toast('Используется встроенный ffmpeg'); } }, 'Встроенный ffmpeg')),
    h('h2', { style: { marginTop: '14px' } }, 'Кодеки в этой сборке'), h('table', { class: 'codecs-tbl' }, rows),
    h('h2', { style: { marginTop: '14px' } }, 'Горячие клавиши'),
    h('pre', {}, 'C — обрезка кадра мышкой (вкл/выкл)\nПробел — пуск/пауза     ← → — кадр     Shift+← → — секунда\nI / O — начало / конец ролика\nA / B — метки куска     X — вырезать кусок A–B\nF или двойной клик — большой просмотр     Esc — обратно\nF11 — окно во весь экран     Delete — убрать файл из списка\nПлеер: Enter — пуск выбранного, N / P — следующий / предыдущий'),
    h('div', { style: { margin: '6px 0' } }, 'NDI: ', h('b', {}, CAPS.ndi ? 'доступен' : 'недоступен')),
    h('div', { class: 'dim', style: { marginTop: '8px' } }, `VLP ${window.__ver || ''}`),
    h('div', { class: 'dim', style: { fontSize: '11px', marginTop: '4px' } }, 'NDI® is a registered trademark of Vizrt NDI AB — ndi.video'));
});


// ───────────────────────── Инструкция: описание, возможности, как пользоваться ─────────────────────────
const K = (...keys) => keys.map((k) => `<kbd>${k}</kbd>`).join('+');
const HELP = [
  ['about', 'О программе', `
<h3>VLP — конвертер и плеер для видеопультов</h3>
<p>VLP готовит видео для медиасерверов и LED-экранов и сразу его показывает. По духу похож на Resolume Alley: перетащили файл — он играет; выбрали кодек — получили ролик, который Resolume, Arena, Avenue и другие системы проигрывают на видеокарте без рывков.</p>
<h4>Что умеет</h4>
<ul>
<li><b>Конвертация</b> в DXV 3 (все четыре варианта), HAP (все четыре), Apple ProRes (все варианты, с альфой), H.264, H.265, VP9, QuickTime Animation, PNG-последовательность и GIF.</li>
<li><b>Несколько файлов сразу</b> — по очереди или параллельно, сколько позволяет компьютер.</li>
<li><b>Обрезка</b>: начало, конец и вырезание кусков из середины.</li>
<li><b>Кадр</b>: новый размер, обрезка кадра мышкой, вписывание или растягивание.</li>
<li><b>Частота кадров и скорость</b> с настоящей перерисовкой кадров (дорисовка движения, смешивание).</li>
<li><b>Ролик из картинок</b> (PNG, JPG…) — длительность каждой картинки и переходы.</li>
<li><b>Склейка</b> нескольких роликов в один.</li>
<li><b>Плеер</b> всех кодеков и контейнеров: сразу запускается, скорость, во весь экран, стоп, несколько плейлистов.</li>
<li><b>Видеовыход</b> на второй монитор, проектор или LED-процессор — с точным размером и положением.</li>
<li><b>NDI</b> — вывод картинки и звука в сеть (Resolume, vMix, OBS).</li>
<li><b>Автообновление</b> на Windows и Mac.</li>
<li><b>Язык интерфейса</b> — овальная кнопка <b>RU / ENG</b> вверху.</li>
</ul>
<div class="tip">Готовый файл сразу сохраняется на диск рядом с исходником и сразу попадает в плеер — его можно тут же проверить или вывести на экран.</div>`],
  ['start', 'Быстрый старт', `
<h3>Быстрый старт за минуту</h3>
<ol>
<li>Перетащите видео в окно (или «+ Добавить»). Ролик сразу начнёт играть в просмотре.</li>
<li>Справа выберите <b>Кодек</b> и <b>Формат</b> — например «DXV 3 → High Quality, With Alpha» или «HAP → Hap Q».</li>
<li>При необходимости задайте размер, обрезку, частоту кадров.</li>
<li>Нажмите <b>«В очередь: N файлов»</b> (или «Конвертировать этот файл»). Задания уходят в <b>Очередь</b>.</li>
<li>Готовый файл появится рядом с исходником и в <b>Плеере</b>. Если имя совпадает с исходником, к нему допишется разрешение, например <i>logo_1920x1080.mov</i>.</li>
</ol>
<div class="tip">Не знаете, что выбрать? Для Resolume: <b>DXV 3</b> или <b>HAP</b>. Для монтажа: <b>ProRes</b>. Для телефона, сайта, телевизора: <b>H.264</b>.</div>`],
  ['convert', 'Конвертация', `
<h3>Звук и проект</h3>
<ul>
<li><b>Звук: выкл / вкл</b> — большая кнопка в шапке. При каждом запуске звук <b>выключен</b>: ни просмотр, ни плеер, ни NDI не выдают звук, пока его не включить. Так звук случайно не уйдёт в зал.</li>
<li><b>Проект</b> (в шапке) — сохраняет всё, что открыто во всех разделах: файлы, их настройки и обрезку, галочки, картинки, склейку и плейлисты, — в файл <b>.vlp</b>. ${K('Ctrl')}+${K('S')} — сохранить, ${K('Ctrl')}+${K('Shift')}+${K('S')} — сохранить как, ${K('Ctrl')}+${K('O')} — открыть. Файл .vlp можно и просто перетащить в окно.</li>
<li><b>Новый проект (сброс)</b> — очищает все разделы и возвращает заводские настройки. Файлы на диске не удаляются, очередь продолжает работу.</li>
</ul>
<h3>Конвертация</h3>
<h4>Простой режим (по умолчанию)</h4>
<p>Новый файл сразу получает <b>простой режим</b>: размер, частота кадров, звук — как у исходника, меняется только кодек, а кодирование идёт самым быстрым способом (переключатель «CPU | GPU» стоит на GPU: видеокартой, если она есть и кадр в её пределах, иначе процессором со скоростью «Очень быстро»). Остальное — размер, обрезку, частоту, качество — меняйте сами. Пока настройки не тронуты, вверху горит зелёная плашка «Простой режим»; кнопка «Вернуть „как у исходника“» возвращает его в один клик, кодек при этом остаётся.</p>
<h4>Несколько файлов — одни настройки</h4>
<ul>
<li>Галочка <b>«Все»</b> над списком отмечает все файлы или снимает отметку со всех.</li>
<li>Когда отмечено больше одного файла, над настройками есть переключатель <b>«Только этот файл / Все отмеченные»</b>. В режиме «Все отмеченные» любое изменение сразу получают все отмеченные файлы — один сетап на всех. Имя и обрезка по времени у каждого свои.</li>
</ul>
<h4>Обрезка по времени</h4>
<ul>
<li>${K('I')} / ${K('O')} — начало и конец ролика (или кнопки под шкалой).</li>
<li>${K('A')} / ${K('B')} — метки куска, ${K('X')} — вырезать кусок A–B из середины. Кусков может быть несколько.</li>
</ul>
<h4>Размер кадра</h4>
<ul>
<li>Готовые размеры (HD, 4K, вертикальные) или свои ширина и высота; можно задать только одну сторону.</li>
<li>Как поместить картинку: <b>вписать</b> (поля), <b>заполнить</b> (обрезать лишнее), <b>растянуть</b>.</li>
<li>Размер подстраивается под требования кодека (например, HAP и DXV — кратно 4), итог виден сразу.</li>
</ul>
<h4>Обрезка кадра мышкой</h4>
<p>Кнопка <b>«✂ Обрезка кадра»</b> на просмотре или ${K('C')}. Тяните рамку прямо на кадре или вводите отступы слева, справа, сверху и снизу. Можно оставить вырезанную часть в её размере или растянуть до исходного разрешения — размер итогового кадра считается сразу.</p>
<h4>Частота кадров</h4>
<p>Новая частота с режимом пересчёта: пропуск/повтор кадров, смешивание или <b>дорисовка движения</b> — кадры между существующими рисуются заново, движение становится плавным.</p>
<h4>Скорость</h4>
<p>Ускорение и замедление, в том числе с дорисовкой кадров (особенно полезно при замедлении). Звук — с сохранением высоты тона, растянутый или выключенный. Есть воспроизведение задом наперёд.</p>
<h4>Качество</h4>
<p>Для сжимающих кодеков — уровень качества от «максимум» до «маленький файл». Если есть подходящая видеокарта, H.264/H.265 можно кодировать ею — в разы быстрее.</p>
<h4>Картинки</h4>
<p>PNG, JPG и другие картинки можно бросать в любой раздел. В конвертации и склейке картинка становится неподвижным клипом (длительность настраивается). Прозрачность везде видна на шахматке, а в плеере на выход идёт на чёрном.</p>
<h4>Пресеты</h4>
<p>Готовые наборы настроек и свои пресеты: сохраните настройки один раз и применяйте к любым файлам.</p>`],
  ['codecs', 'Кодеки и форматы', `
<h3>Кодеки и форматы</h3>
<table>
<tr><th>Кодек</th><th>Варианты</th><th>Для чего</th></tr>
<tr><td><b>DXV 3</b></td><td>Normal / High Quality, без альфы и с альфой</td><td>Resolume Arena/Avenue: играет на видеокарте, много слоёв одновременно. High Quality — чище цвет и градиенты.</td></tr>
<tr><td><b>HAP</b></td><td>Hap, Hap Alpha, Hap Q, Hap Q Alpha</td><td>Resolume, TouchDesigner, Millumin, MadMapper, vMix и другие медиасерверы. Hap Q — выше качество.</td></tr>
<tr><td><b>Apple ProRes</b></td><td>422 Proxy, LT, 422, HQ, 4444, 4444 XQ (+ альфа)</td><td>Монтаж и цветокоррекция, передача мастер-файлов.</td></tr>
<tr><td><b>H.264</b></td><td>High, Main, Baseline</td><td>Самый совместимый: телефоны, сайты, телевизоры, соцсети.</td></tr>
<tr><td><b>H.265 / HEVC</b></td><td>8 и 10 бит</td><td>Вдвое меньше файл при том же качестве; 10 бит — для HDR и градиентов.</td></tr>
<tr><td><b>VP9 (WebM)</b></td><td>без альфы / с альфой</td><td>Сайты и браузерная графика с прозрачностью.</td></tr>
<tr><td><b>QuickTime Animation</b></td><td>RGB / RGBA</td><td>Без потерь, с альфой, для старых систем.</td></tr>
<tr><td><b>PNG-последовательность</b></td><td>RGB / RGBA</td><td>Кадры картинками без потерь — для графики и титров.</td></tr>
<tr><td><b>GIF</b></td><td>256 цветов</td><td>Короткие анимации для мессенджеров и сайтов.</td></tr>
</table>
<p>Варианты «с альфой» сохраняют прозрачность. В списке показываются только те варианты, которые умеет ваша сборка (например, AV1 доступен не на всех Mac).</p>
<div class="tip">Файлы DXV из VLP пока крупнее, чем из Alley: текстуры упакованы проще. Resolume такие файлы поддерживает.</div>`],
  ['limits', 'Пределы разрешения', `
<h3>Какого размера кадр можно сделать</h3>
<p>В самой программе ограничений нет. Пределы есть у кодеков и у видеокарт — и при <b>кодировании</b>, и при <b>показе</b> файла. Цифры для процессора проверены на ffmpeg, который идёт с программой. Для видеокарт — типичные значения; точный предел своей видеокарты программа узнаёт при запуске и учитывает сама.</p>
<div class="tip">Под строкой «На выходе» в настройках размера программа сразу пишет, кто будет кодировать ваш файл, не превышен ли предел и как он потом будет играть.</div>

<h4>Кодирование процессором (работает на любом компьютере)</h4>
<table>
<tr><th>Кодек</th><th>Наибольшая сторона</th><th>Наибольший кадр</th><th>Пример, который точно работает</th></tr>
<tr><td><b>H.264</b></td><td>16 384</td><td>≈ 262 Мп</td><td>16384 × 16000, 8320 × 1248</td></tr>
<tr><td><b>H.265 (HEVC)</b></td><td>32 768</td><td>≈ 200 Мп</td><td>16384 × 12288, 32768 × 512</td></tr>
<tr><td><b>ProRes 422 / HQ / 4444</b></td><td>65 535</td><td>≈ 134 Мп</td><td>16384 × 8192, 65535 × 256</td></tr>
<tr><td><b>ProRes 4444 с альфой</b></td><td>32 768</td><td>≈ 67 Мп</td><td>16384 × 4096</td></tr>
<tr><td><b>HAP (все виды)</b></td><td>32 768*</td><td>≈ 134 Мп</td><td>16384 × 8192</td></tr>
<tr><td><b>DXV (все виды)</b></td><td>32 768*</td><td>≈ 134 Мп</td><td>16384 × 8192</td></tr>
<tr><td><b>VP9 (WebM)</b></td><td>16 384</td><td>≈ 67 Мп</td><td>16384 × 2048, 8192 × 4352</td></tr>
<tr><td><b>AV1</b></td><td>16 384 по ширине, 8 704 по высоте</td><td>≈ 142 Мп</td><td>16384 × 8704</td></tr>
<tr><td><b>QuickTime Animation, PNG, GIF</b></td><td>65 535</td><td>≈ 134 Мп</td><td>16384 × 8192</td></tr>
</table>
<p>* HAP и DXV закодировать можно и больше, но сыграть — только до 16 384 по стороне (см. «Показ» ниже).<br>
Чем больше кадр, тем больше нужно оперативной памяти: кадр 16384 × 8192 занимает в работе несколько гигабайт.</p>

<h4>Кодирование видеокартой (переключатель «CPU | GPU»)</h4>
<p>Видеокарта кодирует в разы быстрее, но только H.264 и H.265 и только до своего предела. У неё два отдельных предела — по ширине и по высоте: узкий кадр не позволяет сделать его шире.</p>
<table>
<tr><th>Видеокарта</th><th>H.264</th><th>H.265</th></tr>
<tr><td><b>NVIDIA</b> (NVENC)</td><td>до 4096 × 4096</td><td>до 8192 × 8192 (GTX 10xx и новее; старые — до 4096)</td></tr>
<tr><td><b>Intel</b> (Quick Sync)</td><td>до 4096 × 2304</td><td>до 8192 × 8192 (10-е поколение и новее; старые — до 4096 × 2304)</td></tr>
<tr><td><b>AMD</b> (AMF)</td><td>около 4096 × 2160</td><td>около 4096 × 2160, на новых картах больше</td></tr>
<tr><td><b>Mac Apple Silicon</b></td><td>до 4096 × 2304</td><td>до 8192 × 4320</td></tr>
<tr><td><b>Mac на Intel</b></td><td>часто до 1920 × 1080, новые — до 4096 × 2304</td><td>только с 6-го поколения Intel, до 4096 × 2304</td></tr>
</table>
<p>Если кадр больше предела видеокарты, программа сама кодирует его процессором и пишет об этом в задании. Если видеокарта откажет по другой причине — тоже сама перекодирует процессором.</p>

<h4>Показ: как файл будет играть</h4>
<table>
<tr><th>Кодек</th><th>Кто распаковывает при показе</th><th>Предел, чтобы играло легко</th></tr>
<tr><td><b>DXV, HAP</b></td><td>видеокарта (как текстуры)</td><td>до 16 384 по стороне — больше видеокарта не загрузит вообще</td></tr>
<tr><td><b>H.264</b></td><td>видеокарта</td><td>до 4096 по стороне; больше — распаковывает процессор (тяжело), железные плееры могут не открыть</td></tr>
<tr><td><b>H.265, AV1</b></td><td>видеокарта</td><td>до 8192 по стороне на современных видеокартах; больше — процессор</td></tr>
<tr><td><b>ProRes, QuickTime Animation, PNG</b></td><td>процессор</td><td>до 4K легко, больше — нужен мощный процессор и быстрый диск</td></tr>
</table>
<div class="tip">Железные плееры (LED-контроллеры с медиаплеером, телевизоры, приставки) обычно открывают H.264 только до 4096 по ширине, H.265 — до 4096 или 8192. Узнайте предел своего плеера заранее.</div>

<h4>Широкий кадр для LED-экрана (например, 8320 × 1248 — и шире, до 16 384 × 1248)</h4>
<ul>
<li><b>DXV или HAP</b> — лучший вариант для Resolume и медиасерверов: видеокарта играет кадр до 16 384 по стороне — например, 16384 × 1248 как есть, точка в точку. Минус — большие файлы.</li>
<li><b>MP4 процессором</b> — H.264 и H.265 закодируют и 16384 × 1248. Файл маленький и правильный, но при показе его распаковывает процессор: на мощном компьютере играет, на слабом — с пропусками.</li>
<li><b>Сложить кадр</b> — разрезать полосу на 2–3 части и поставить их друг под другом (8320 × 1248 → 3 части, 2774 × 3744 — H.264 и H.265 на видеокарте; 16384 × 1248 → 2 части, 8192 × 2496 — только H.265 на видеокарте). Тогда видеокарта и кодирует, и играет MP4; на медиасервере части раскладывают обратно (в Resolume — Advanced Output).</li>
<li><b>Разрезать на несколько файлов</b> — каждый в пределах видеокарты, играть их синхронно на разных слоях или выходах.</li>
</ul>`],
  ['slides', 'Из картинок', `
<h3>Ролик из картинок</h3>
<ol>
<li>Вкладка <b>«Из картинок»</b> — перетащите PNG, JPG, TIFF и другие картинки.</li>
<li>Порядок меняется перетаскиванием в списке.</li>
<li>Задайте длительность каждой картинки (общую или свою для каждой).</li>
<li>Переходы — включить или выключить, выбрать вид и длительность.</li>
<li>Размер кадра, частота, кодек — как при обычной конвертации. Можно добавить звук.</li>
<li>Нажмите <b>«В очередь»</b>.</li>
</ol>
<p>Прозрачность PNG сохраняется, если выбран кодек с альфой.</p>`],
  ['merge', 'Склейка', `
<h3>Склейка роликов</h3>
<ol>
<li>Вкладка <b>«Склейка»</b> — добавьте ролики и расставьте их по порядку.</li>
<li>Выберите общий размер кадра и способ вписывания разных роликов.</li>
<li>Выберите кодек и нажмите <b>«Склеить в один»</b>. Получится один файл.</li>
</ol>
<p>Ролики могут быть разных размеров, частот и кодеков — VLP приведёт их к одному виду.</p>`],
  ['queue', 'Очередь', `
<h3>Очередь</h3>
<ul>
<li>Все задания собираются во вкладке <b>«Очередь»</b>. Статус: <b style="color:var(--acc)">в работе</b>, <b style="color:var(--green)">готово</b>, <b style="color:var(--red)">ошибка</b> (с причиной).</li>
<li><b>Одновременно</b> — сколько заданий выполнять сразу. <b>«Авто — по нагрузке»</b> оценивает каждое задание: сколько оно займёт процессора (кодек, размер кадра, распаковка исходника), видеокарты (у NVIDIA до 3 сессий кодирования сразу, у Intel, AMD и Mac — 2) и памяти, и запускает следующее, только если на него есть запас. Например, два 4K-файла в H.264 процессором пойдут по одному — вместе они не быстрее, а вот несколько файлов в HAP или на видеокарте пойдут сразу. Почему сейчас не больше — написано справа вверху.</li>
<li>«Пауза очереди» — новые задания не начинаются; «Убрать готовые» чистит список.</li>
<li>У задания с ошибкой есть кнопка «повторить».</li>
<li><b>Если конвертация не удалась</b>, задание пишет по-русски, что случилось и что сделать (например: «Видеокарта не приняла кадр 8320 × 1248 — он больше её предела. Что сделать: переключите на CPU…»). «Подробности» показывают исходный текст ffmpeg, «Скопировать для разработчика» — копирует всё вместе с командой.</li>
<li>Если видеокарта отказала, программа сама перекодирует файл процессором и напишет причину — задание при этом не падает.</li>
</ul>
<div class="tip">Готовые файлы сразу сохраняются на диск и добавляются в Плеер — можно проверять, не дожидаясь всей очереди.</div>`],
  ['player', 'Плеер', `
<h3>Плеер</h3>
<p>Играет все кодеки и контейнеры, как VLC: DXV, HAP, ProRes, H.264/265, VP9, AV1, Animation, MXF, MKV и другие. Файл читается прямо с диска и запускается сразу, как только вы его положили.</p>
<p><b>DXV и HAP</b> идут прямо на видеокарту, как в Alley: кадр не разворачивается процессором в пиксели, поэтому даже 4K играет легко. Ролики с прозрачностью показываются на шахматке.</p>
<h4>Управление</h4>
<ul>
<li>${K('Пробел')} — пуск/пауза; ${K('←')} ${K('→')} — кадр; ${K('Shift')}+${K('←')} ${K('→')} — секунда.</li>
<li><b>Скорость</b> — от ×0.25 до ×8.</li>
<li><b>⛶</b> или ${K('Alt')}+${K('Enter')} — во весь экран.</li>
<li><b>■ Стоп</b> или ${K('S')} — остановить и вернуть в начало; выход гаснет (затемнение), пока не запустите ролик снова.</li>
<li>${K('Enter')} — запустить выбранный ролик, ${K('N')} / ${K('P')} — следующий / предыдущий.</li>
</ul>
<h4>Плейлист</h4>
<ul>
<li><b>Повтор</b>: без повтора, повтор ролика, повтор плейлиста.</li>
<li><b>После ролика</b>: следующий или стоп; <b>пауза между</b> роликами в секундах.</li>
<li>Играющий ролик отмечен «В ЭФИРЕ».</li>
<li>Повтор ролика и переход к следующему идут <b>без паузы</b>: следующий ролик заранее готовится на выходе во второй деке.</li>
<li><b>Несколько плейлистов</b> — вкладками над списком: «+ Плейлист» добавляет, двойной клик — переименовать, × — закрыть. Можно смотреть один плейлист, пока играет другой.</li>
<li><b>Сохранить… / Открыть…</b> — плейлист в файле .m3u8 (откроется и в VLC). Плейлисты сохраняются и между запусками программы.</li>
<li>Пока ничего не играет, в просмотре — заставка VLP.</li>
</ul>`],
  ['output', 'Видеовыход и NDI', `
<h3>Видеовыход и NDI</h3>
<h4>Экран</h4>
<ol>
<li>Нажмите кнопку <b>«Выход»</b> вверху справа. Показаны все подключённые дисплеи с разрешением, масштабом и частотой.</li>
<li>Выберите дисплей — на нём откроется картинка во весь экран. Кнопка выхода загорится <b style="color:var(--green)">зелёным</b>.</li>
<li>Как разместить картинку: <b>Вписать</b>, <b>Заполнить</b>, <b>Растянуть</b> или <b>Точно</b> — ширина, высота и положение от левого верхнего угла в пикселях экрана (удобно для LED-процессоров).</li>
</ol>
<ul>
<li><b>Затемнить</b> — чёрный экран, ролик продолжает идти.</li>
<li><b>Тестовая таблица</b> — временно вместо сигнала: стоит там же и такого же размера, подписана реальным разрешением.</li>
<li><b>Выключить экран</b> — ${K('Ctrl')}+${K('Shift')}+${K('D')} (на Mac ${K('⌘')}+${K('Shift')}+${K('D')}) работает, даже если выход закрыл окно программы.</li>
</ul>
<h4>NDI — вывод в сеть</h4>
<ul>
<li>«Включить NDI», имя источника, разрешение (готовое или <b>«Своё…»</b> — любая ширина и высота, чётные числа от 16 до 7680), кадры в секунду и вписывание.</li>
<li><b>Альфа-канал</b> (по умолчанию выключен) — прозрачные места уходят в NDI прозрачными; выключен — на чёрном.</li>
<li>Картинка и звук видны в Resolume, vMix, OBS, NDI Studio Monitor в той же сети. Показывается число подключённых приёмников.</li>
<li>Экран и NDI можно включать одновременно.</li>
</ul>`],
  ['keys', 'Горячие клавиши', `
<h3>Горячие клавиши</h3>
<table>
<tr><td>${K('Ctrl')}+${K('S')} / ${K('Ctrl')}+${K('O')}</td><td>Сохранить / открыть проект</td></tr>
<tr><td>${K('Пробел')}</td><td>Пуск / пауза</td></tr>
<tr><td>${K('←')} ${K('→')}</td><td>Кадр назад / вперёд</td></tr>
<tr><td>${K('Shift')}+${K('←')} ${K('→')}</td><td>Секунда назад / вперёд</td></tr>
<tr><td>${K('Home')} / ${K('End')}</td><td>В начало / в конец</td></tr>
<tr><td>${K('I')} / ${K('O')}</td><td>Начало / конец ролика</td></tr>
<tr><td>${K('A')} / ${K('B')} / ${K('X')}</td><td>Метки куска и вырезать кусок</td></tr>
<tr><td>${K('C')}</td><td>Обрезка кадра мышкой (вкл/выкл)</td></tr>
<tr><td>${K('S')}</td><td>Стоп: остановить и в начало (в плеере выход гаснет)</td></tr>
<tr><td>${K('F')} или двойной клик</td><td>Большой просмотр (${K('Esc')} — обратно)</td></tr>
<tr><td>${K('Alt')}+${K('Enter')}</td><td>Просмотр во весь экран</td></tr>
<tr><td>${K('F11')}</td><td>Окно программы во весь экран</td></tr>
<tr><td>${K('Delete')}</td><td>Убрать файл из списка</td></tr>
<tr><td>${K('Enter')} / ${K('N')} / ${K('P')}</td><td>Плеер: пуск выбранного / следующий / предыдущий</td></tr>
<tr><td>${K('Ctrl')}+${K('Shift')}+${K('D')}</td><td>Выключить видеовыход</td></tr>
<tr><td>${K('Esc')}</td><td>Закрыть окно или меню</td></tr>
</table>
<p class="dim">Клавиши работают и в русской раскладке.</p>`],
  ['update', 'Обновления', `
<h3>Обновления</h3>
<ul>
<li>Программа проверяет новые версии сама каждые несколько минут и сразу предлагает обновиться.</li>
<li>Номер версии — вверху справа (⟳). Нажмите на него, чтобы проверить вручную.</li>
<li>Windows с установкой — тихо ставится поверх и перезапускается. Без установки — заменяет файлы в своей папке. Mac — заменяет приложение (или открывает образ DMG).</li>
<li>Каждый файл проверяется по контрольной сумме перед установкой.</li>
</ul>
<p>Все версии: страница скачивания — slavahoh1976-ops.github.io/nalley/download</p>`],
];
const HELP_EN = [
  ['about', 'About', `
<h3>VLP — a converter and player for video control rooms</h3>
<p>VLP prepares video for media servers and LED screens and plays it right away. It works in the spirit of Resolume Alley: drop a file and it plays; pick a codec and you get a clip that Resolume Arena, Avenue and other systems play on the GPU without stutter.</p>
<h4>Features</h4>
<ul>
<li><b>Conversion</b> to DXV 3 (all four variants), HAP (all four), Apple ProRes (all variants, with alpha), H.264, H.265, VP9, QuickTime Animation, PNG sequence and GIF.</li>
<li><b>Batch processing</b> — one file after another or several in parallel, as far as the computer allows.</li>
<li><b>Trimming</b>: In, Out and cutting segments out of the middle.</li>
<li><b>Frame</b>: new size, crop with the mouse, fit or stretch.</li>
<li><b>Frame rate and speed</b> with real frame re-rendering (motion interpolation, frame blending).</li>
<li><b>Video from images</b> (PNG, JPG…) — per-image duration and transitions.</li>
<li><b>Merging</b> several clips into one.</li>
<li><b>Player</b> for all codecs and containers: instant start, speed control, full screen, stop, multiple playlists.</li>
<li><b>Video output</b> to a second monitor, projector or LED processor — with exact size and position.</li>
<li><b>NDI</b> — picture and audio over the network (Resolume, vMix, OBS).</li>
<li><b>Automatic updates</b> on Windows and Mac.</li>
<li><b>Interface language</b> — the oval <b>RU / ENG</b> button at the top.</li>
</ul>
<div class="tip">A finished file is saved to disk next to the source and added to the Player immediately — you can check it or send it to the output right away.</div>`],
  ['start', 'Quick Start', `
<h3>Quick start in one minute</h3>
<ol>
<li>Drop a video into the window (or click “+ Add”). The clip starts playing in the preview right away.</li>
<li>On the right, choose the <b>Codec</b> and <b>Format</b> — for example “DXV 3 → High Quality, With Alpha” or “HAP → Hap Q”.</li>
<li>If needed, set the size, crop and frame rate.</li>
<li>Click <b>“Add to Queue: N files”</b> (or “Convert this file”). Jobs go to the <b>Queue</b>.</li>
<li>The finished file appears next to the source and in the <b>Player</b>. If the name matches the source, the resolution is appended, e.g. <i>logo_1920x1080.mov</i>.</li>
</ol>
<div class="tip">Not sure what to choose? For Resolume: <b>DXV 3</b> or <b>HAP</b>. For editing: <b>ProRes</b>. For phones, websites and TVs: <b>H.264</b>.</div>`],
  ['convert', 'Convert', `
<h3>Sound and project</h3>
<ul>
<li><b>Sound: off / on</b> — the large button in the header. Sound is <b>off</b> every time the program starts: preview, player and NDI give no sound until you turn it on, so it never reaches the room by accident.</li>
<li><b>Project</b> (header) saves everything open in all sections — files, their settings and trims, check marks, images, merge and playlists — to a <b>.vlp</b> file. ${K('Ctrl')}+${K('S')} — save, ${K('Ctrl')}+${K('Shift')}+${K('S')} — save as, ${K('Ctrl')}+${K('O')} — open. You can also drop a .vlp file into the window.</li>
<li><b>New Project (reset)</b> clears all sections and restores default settings. Files on disk are not deleted; the queue keeps running.</li>
</ul>
<h3>Convert</h3>
<h4>Simple mode (default)</h4>
<p>A new file starts in <b>simple mode</b>: size, frame rate and audio stay as in the source, only the codec changes, and encoding uses the fastest way (the GPU if there is one and the frame fits its limits, otherwise the CPU at “Very fast”). Change size, crop, frame rate or quality yourself. While nothing is changed, a green “Simple mode” bar is shown at the top; the “Back to ‘as source’” button restores it in one click and keeps the codec.</p>
<h4>Many files — one set of settings</h4>
<ul>
<li>The <b>All</b> check box above the list checks or unchecks every file.</li>
<li>With more than one file checked, a <b>This file only / All checked</b> switch appears above the settings. In “All checked” mode every change goes to all checked files at once. Each file keeps its own name and time trim.</li>
</ul>
<h4>Trimming</h4>
<ul>
<li>${K('I')} / ${K('O')} — clip In and Out (or the buttons under the timeline).</li>
<li>${K('A')} / ${K('B')} — segment marks, ${K('X')} — cut segment A–B out of the middle. You can cut several segments.</li>
</ul>
<h4>Frame size</h4>
<ul>
<li>Standard sizes (HD, 4K, vertical) or a custom width and height; you can set only one side.</li>
<li>How the picture is placed: <b>fit</b> (letterbox), <b>fill</b> (crop the excess), <b>stretch</b>.</li>
<li>The size is adjusted to the codec's requirements (e.g. HAP and DXV need multiples of 4); the result is shown immediately.</li>
</ul>
<h4>Crop with the mouse</h4>
<p>The <b>“✂ Crop Frame”</b> button on the preview or ${K('C')}. Drag the box right on the frame or enter the left, right, top and bottom offsets. Keep the cropped area at its own size or stretch it to the source resolution — the output frame size is calculated instantly.</p>
<h4>Frame rate</h4>
<p>A new frame rate with a conversion method: drop/repeat frames, frame blending or <b>motion interpolation</b> — frames between the existing ones are drawn anew and motion becomes smooth.</p>
<h4>Speed</h4>
<p>Speed-up and slow-down, including with frame interpolation (especially useful for slow motion). Audio keeps its pitch, is stretched like tape, or is removed. Reverse playback is available.</p>
<h4>Quality</h4>
<p>For compressing codecs — a quality level from “maximum” to “small file”. With a suitable GPU, H.264/H.265 can be encoded on it — several times faster.</p>
<h4>Images</h4>
<p>PNG, JPG and other images can be dropped into any section. In Convert and Merge an image becomes a still clip (duration is adjustable). Transparency is always shown over a checkerboard; in the Player the video output shows it on black.</p>
<h4>Presets</h4>
<p>Built-in setting sets and your own presets: save the settings once and apply them to any files.</p>`],
  ['codecs', 'Codecs & Formats', `
<h3>Codecs and formats</h3>
<table>
<tr><th>Codec</th><th>Variants</th><th>Use</th></tr>
<tr><td><b>DXV 3</b></td><td>Normal / High Quality, with or without alpha</td><td>Resolume Arena/Avenue: decoded on the GPU, many layers at once. High Quality gives cleaner color and gradients.</td></tr>
<tr><td><b>HAP</b></td><td>Hap, Hap Alpha, Hap Q, Hap Q Alpha</td><td>Resolume, TouchDesigner, Millumin, MadMapper, vMix and other media servers. Hap Q has higher quality.</td></tr>
<tr><td><b>Apple ProRes</b></td><td>422 Proxy, LT, 422, HQ, 4444, 4444 XQ (+ alpha)</td><td>Editing and color grading, master file delivery.</td></tr>
<tr><td><b>H.264</b></td><td>High, Main, Baseline</td><td>The most compatible: phones, websites, TVs, social media.</td></tr>
<tr><td><b>H.265 / HEVC</b></td><td>8 and 10 bit</td><td>Half the file size at the same quality; 10-bit for HDR and gradients.</td></tr>
<tr><td><b>VP9 (WebM)</b></td><td>with / without alpha</td><td>Websites and browser graphics with transparency.</td></tr>
<tr><td><b>QuickTime Animation</b></td><td>RGB / RGBA</td><td>Lossless, with alpha, for legacy systems.</td></tr>
<tr><td><b>PNG sequence</b></td><td>RGB / RGBA</td><td>Lossless frames as images — for graphics and titles.</td></tr>
<tr><td><b>GIF</b></td><td>256 colors</td><td>Short animations for messengers and websites.</td></tr>
</table>
<p>“With alpha” variants keep transparency. The list shows only the variants your build supports (e.g. AV1 is not available on every Mac).</p>
<div class="tip">DXV files from VLP are currently larger than those from Alley: the textures are packed more simply. Resolume supports these files.</div>`],
  ['limits', 'Resolution Limits', `
<h3>How large a frame can be</h3>
<p>The program itself has no limit. Limits come from codecs and GPUs — both when <b>encoding</b> and when the file is <b>played</b>. CPU figures were tested with the ffmpeg that ships with the program. GPU figures are typical values; the program measures your own GPU's limit at start-up and takes it into account.</p>
<div class="tip">Below the “Output” line in the size settings the program tells you who will encode your file, whether a limit is exceeded and how it will play.</div>

<h4>CPU encoding (works on any computer)</h4>
<table>
<tr><th>Codec</th><th>Longest side</th><th>Largest frame</th><th>Known-good example</th></tr>
<tr><td><b>H.264</b></td><td>16,384</td><td>≈ 262 MP</td><td>16384 × 16000, 8320 × 1248</td></tr>
<tr><td><b>H.265 (HEVC)</b></td><td>32,768</td><td>≈ 200 MP</td><td>16384 × 12288, 32768 × 512</td></tr>
<tr><td><b>ProRes 422 / HQ / 4444</b></td><td>65,535</td><td>≈ 134 MP</td><td>16384 × 8192, 65535 × 256</td></tr>
<tr><td><b>ProRes 4444 with alpha</b></td><td>32,768</td><td>≈ 67 MP</td><td>16384 × 4096</td></tr>
<tr><td><b>HAP (all kinds)</b></td><td>32,768*</td><td>≈ 134 MP</td><td>16384 × 8192</td></tr>
<tr><td><b>DXV (all kinds)</b></td><td>32,768*</td><td>≈ 134 MP</td><td>16384 × 8192</td></tr>
<tr><td><b>VP9 (WebM)</b></td><td>16,384</td><td>≈ 67 MP</td><td>16384 × 2048, 8192 × 4352</td></tr>
<tr><td><b>AV1</b></td><td>16,384 wide, 8,704 high</td><td>≈ 142 MP</td><td>16384 × 8704</td></tr>
<tr><td><b>QuickTime Animation, PNG, GIF</b></td><td>65,535</td><td>≈ 134 MP</td><td>16384 × 8192</td></tr>
</table>
<p>* HAP and DXV can be encoded larger, but they only play up to 16,384 per side (see “Playback” below).<br>
The larger the frame, the more memory it needs: a 16384 × 8192 frame takes several gigabytes while processing.</p>

<h4>GPU encoding (the “CPU | GPU” switch)</h4>
<p>The GPU encodes many times faster, but only H.264 and H.265 and only up to its own limit. It has two separate limits — width and height: a short frame does not allow a wider one.</p>
<table>
<tr><th>GPU</th><th>H.264</th><th>H.265</th></tr>
<tr><td><b>NVIDIA</b> (NVENC)</td><td>up to 4096 × 4096</td><td>up to 8192 × 8192 (GTX 10xx and newer; older — up to 4096)</td></tr>
<tr><td><b>Intel</b> (Quick Sync)</td><td>up to 4096 × 2304</td><td>up to 8192 × 8192 (10th gen and newer; older — up to 4096 × 2304)</td></tr>
<tr><td><b>AMD</b> (AMF)</td><td>about 4096 × 2160</td><td>about 4096 × 2160, more on newer cards</td></tr>
<tr><td><b>Mac Apple Silicon</b></td><td>up to 4096 × 2304</td><td>up to 8192 × 4320</td></tr>
<tr><td><b>Intel Mac</b></td><td>often up to 1920 × 1080, newer — up to 4096 × 2304</td><td>6th-gen Intel and newer only, up to 4096 × 2304</td></tr>
</table>
<p>If the frame is larger than the GPU limit, the program encodes it on the CPU and says so in the job. If the GPU fails for any other reason, the program re-encodes on the CPU by itself.</p>

<h4>Playback: how the file will play</h4>
<table>
<tr><th>Codec</th><th>Decoded by</th><th>Limit for easy playback</th></tr>
<tr><td><b>DXV, HAP</b></td><td>GPU (as textures)</td><td>up to 16,384 per side — larger will not load at all</td></tr>
<tr><td><b>H.264</b></td><td>GPU</td><td>up to 4096 per side; larger is decoded by the CPU (heavy), hardware players may refuse it</td></tr>
<tr><td><b>H.265, AV1</b></td><td>GPU</td><td>up to 8192 per side on modern GPUs; larger — CPU</td></tr>
<tr><td><b>ProRes, QuickTime Animation, PNG</b></td><td>CPU</td><td>easy up to 4K; larger needs a strong CPU and a fast disk</td></tr>
</table>
<div class="tip">Hardware players (LED controllers with a media player, TVs, set-top boxes) usually open H.264 only up to 4096 wide, H.265 up to 4096 or 8192. Check your player's limit in advance.</div>

<h4>Wide frame for an LED screen (e.g. 8320 × 1248 — and wider, up to 16,384 × 1248)</h4>
<ul>
<li><b>DXV or HAP</b> — the best choice for Resolume and media servers: the GPU plays frames up to 16,384 per side — e.g. 16384 × 1248 as is, pixel for pixel. Downside — large files.</li>
<li><b>MP4 on the CPU</b> — H.264 and H.265 encode even 16384 × 1248. A small, valid file, but playback is decoded by the CPU: plays on a strong computer, drops frames on a weak one.</li>
<li><b>Fold the frame</b> — cut the strip into 2–3 parts and stack them (8320 × 1248 → 3 parts, 2774 × 3744 — H.264 and H.265 on the GPU; 16384 × 1248 → 2 parts, 8192 × 2496 — H.265 on the GPU only). The GPU then encodes and plays the MP4; the media server puts the parts back (Advanced Output in Resolume).</li>
<li><b>Split into several files</b> — each within the GPU limit, played in sync on different layers or outputs.</li>
</ul>`],
  ['slides', 'From Images', `
<h3>Video from images</h3>
<ol>
<li>The <b>“From Images”</b> tab — drop PNG, JPG, TIFF and other images.</li>
<li>Drag in the list to change the order.</li>
<li>Set the duration of each image (one for all or individually).</li>
<li>Transitions — turn on or off, choose the type and duration.</li>
<li>Frame size, frame rate and codec — as in a normal conversion. You can add audio.</li>
<li>Click <b>“Add to Queue”</b>.</li>
</ol>
<p>PNG transparency is kept if a codec with alpha is selected.</p>`],
  ['merge', 'Merge', `
<h3>Merging clips</h3>
<ol>
<li>The <b>“Merge”</b> tab — add clips and arrange them in order.</li>
<li>Choose the common frame size and how clips of different sizes are fitted.</li>
<li>Choose a codec and click <b>“Merge into One”</b>. You get a single file.</li>
</ol>
<p>Clips may differ in size, frame rate and codec — VLP brings them to one format.</p>`],
  ['queue', 'Queue', `
<h3>Queue</h3>
<ul>
<li>All jobs are collected in the <b>“Queue”</b> tab. Status: <b style="color:var(--acc)">running</b>, <b style="color:var(--green)">done</b>, <b style="color:var(--red)">error</b> (with the reason).</li>
<li><b>Parallel jobs</b> — how many jobs run at once. <b>“Auto — by load”</b> estimates each job: how much CPU it needs (codec, frame size, decoding the source), GPU (NVIDIA up to 3 encoding sessions at once; Intel, AMD and Mac — 2) and memory, and starts the next one only if there is room. For example, two 4K H.264 files on the CPU run one by one — together they are not faster — while several HAP or GPU files run at once. Why not more right now is shown at the top right.</li>
<li>“Pause Queue” — new jobs do not start; “Remove Finished” clears the list.</li>
<li>A failed job has a “Retry” button.</li>
<li><b>If a conversion fails</b>, the job says in plain words what happened and what to do (e.g. “The GPU rejected the 8320 × 1248 frame — it is over its limit. What to do: switch to CPU…”). “Details” shows the raw ffmpeg text, “Copy for the developer” copies everything together with the command.</li>
<li>If the GPU fails, the program re-encodes the file on the CPU by itself and states the reason — the job does not fail.</li>
</ul>
<div class="tip">Finished files are saved to disk and added to the Player immediately — you can check them without waiting for the whole queue.</div>`],
  ['player', 'Player', `
<h3>Player</h3>
<p>Plays all codecs and containers, like VLC: DXV, HAP, ProRes, H.264/265, VP9, AV1, Animation, MXF, MKV and more. The file is read directly from disk and starts as soon as you drop it.</p>
<p><b>DXV and HAP</b> go straight to the GPU, like in Alley: the CPU does not expand frames into pixels, so even 4K plays easily. Clips with transparency are shown over a checkerboard.</p>
<h4>Controls</h4>
<ul>
<li>${K('Space')} — play/pause; ${K('←')} ${K('→')} — frame; ${K('Shift')}+${K('←')} ${K('→')} — second.</li>
<li><b>Speed</b> — from ×0.25 to ×8.</li>
<li><b>⛶</b> or ${K('Alt')}+${K('Enter')} — full screen.</li>
<li><b>■ Stop</b> or ${K('S')} — stop and return to the start; the output goes black until you play a clip again.</li>
<li>${K('Enter')} — play the selected clip, ${K('N')} / ${K('P')} — next / previous.</li>
</ul>
<h4>Playlists</h4>
<ul>
<li><b>Repeat</b>: no repeat, repeat clip, repeat playlist.</li>
<li><b>After clip</b>: next or stop; <b>gap between</b> clips in seconds.</li>
<li>The playing clip is marked “ON AIR”.</li>
<li>Clip repeat and moving to the next clip are <b>gapless</b>: the next clip is prepared in advance on a second output deck.</li>
<li><b>Multiple playlists</b> — tabs above the list: “+ Playlist” adds one, double-click renames, × closes. You can browse one playlist while another is playing.</li>
<li><b>Save… / Open…</b> — a playlist as an .m3u8 file (also opens in VLC). Playlists are also kept between program launches.</li>
<li>While nothing is playing, the preview shows the VLP splash screen.</li>
</ul>`],
  ['output', 'Video Out & NDI', `
<h3>Video output and NDI</h3>
<h4>Display</h4>
<ol>
<li>Click the <b>“Video Out”</b> button at the top right. All connected displays are listed with resolution, scaling and refresh rate.</li>
<li>Choose a display — the picture opens on it full screen. The output button turns <b style="color:var(--green)">green</b>.</li>
<li>How the picture is placed: <b>Fit</b>, <b>Fill</b>, <b>Stretch</b> or <b>Exact</b> — width, height and position from the top-left corner in display pixels (handy for LED processors).</li>
</ol>
<ul>
<li><b>Black Out</b> — black screen while the clip keeps running.</li>
<li><b>Test Pattern</b> — temporarily replaces the signal: same position and size, labeled with the real resolution.</li>
<li><b>Turn Off Display</b> — ${K('Ctrl')}+${K('Shift')}+${K('D')} (on Mac ${K('⌘')}+${K('Shift')}+${K('D')}) works even if the output covers the program window.</li>
</ul>
<h4>NDI — network output</h4>
<ul>
<li>“Turn On NDI”, source name, resolution (a preset or <b>“Custom…”</b> — any width and height, even numbers from 16 to 7680), frames per second and fit.</li>
<li><b>Alpha channel</b> (off by default) — transparent areas are sent over NDI as transparent; when off, they are sent on black.</li>
<li>Picture and audio are visible in Resolume, vMix, OBS and NDI Studio Monitor on the same network. The number of connected receivers is shown.</li>
<li>Display output and NDI can run at the same time.</li>
</ul>`],
  ['keys', 'Keyboard Shortcuts', `
<h3>Keyboard shortcuts</h3>
<table>
<tr><td>${K('Ctrl')}+${K('S')} / ${K('Ctrl')}+${K('O')}</td><td>Save / open project</td></tr>
<tr><td>${K('Space')}</td><td>Play / pause</td></tr>
<tr><td>${K('←')} ${K('→')}</td><td>Frame back / forward</td></tr>
<tr><td>${K('Shift')}+${K('←')} ${K('→')}</td><td>Second back / forward</td></tr>
<tr><td>${K('Home')} / ${K('End')}</td><td>To start / to end</td></tr>
<tr><td>${K('I')} / ${K('O')}</td><td>Clip In / Out</td></tr>
<tr><td>${K('A')} / ${K('B')} / ${K('X')}</td><td>Segment marks and cut segment</td></tr>
<tr><td>${K('C')}</td><td>Crop frame with the mouse (on/off)</td></tr>
<tr><td>${K('S')}</td><td>Stop: stop and return to start (in the player the output goes black)</td></tr>
<tr><td>${K('F')} or double-click</td><td>Large view (${K('Esc')} — back)</td></tr>
<tr><td>${K('Alt')}+${K('Enter')}</td><td>Preview full screen</td></tr>
<tr><td>${K('F11')}</td><td>Program window full screen</td></tr>
<tr><td>${K('Delete')}</td><td>Remove file from list</td></tr>
<tr><td>${K('Enter')} / ${K('N')} / ${K('P')}</td><td>Player: play selected / next / previous</td></tr>
<tr><td>${K('Ctrl')}+${K('Shift')}+${K('D')}</td><td>Turn off video output</td></tr>
<tr><td>${K('Esc')}</td><td>Close a window or menu</td></tr>
</table>
<p class="dim">Shortcuts also work with the Russian keyboard layout.</p>`],
  ['update', 'Updates', `
<h3>Updates</h3>
<ul>
<li>The program checks for new versions every few minutes and offers to update right away.</li>
<li>The version number is at the top right (⟳). Click it to check manually.</li>
<li>Windows installer version — installs silently over the old one and restarts. Portable version — replaces the files in its folder. Mac — replaces the application (or opens the DMG image).</li>
<li>Every file is verified by checksum before installation.</li>
</ul>
<p>All versions: download page — slavahoh1976-ops.github.io/nalley/download</p>`],
];
const helpPages = () => (window.I18N && I18N.lang === 'en' ? HELP_EN : HELP);
let helpShow = null;
function openHelp(page) {
  modal((box, close) => {
    box.classList.add('help');
    const pageEl = h('div', { class: 'help-page' });
    const nav = h('nav', { class: 'help-nav' });
    const show = (id) => {
      const H = helpPages(), it = H.find((x) => x[0] === id) || H[0];
      pageEl.innerHTML = it[2]; pageEl.scrollTop = 0;
      nav.querySelectorAll('button').forEach((b) => b.classList.toggle('on', b.dataset.id === it[0]));
      store.set('helpPage', it[0]);
    };
    for (const [id, title] of helpPages()) nav.append(h('button', { 'data-id': id, onclick: () => show(id) }, title));
    helpShow = () => { nav.replaceChildren(...helpPages().map(([id, title]) => h('button', { 'data-id': id, onclick: () => show(id) }, title))); show(store.get('helpPage', 'about')); };
    box.append(
      h('div', { class: 'help-head' }, h('h2', {}, `Инструкция · VLP ${vNum(APP_VER).join('.')}`), h('button', { class: 'btn ghost sm', onclick: close }, 'Закрыть')),
      h('div', { class: 'help-body' }, nav, pageEl));
    show(page || store.get('helpPage', 'about'));
  });
  // класс окна помощи снимаем при следующем открытии другого окна
  const off = new MutationObserver(() => { if ($('modal').hidden) { $('modalBox').classList.remove('help'); helpShow = null; off.disconnect(); } });
  off.observe($('modal'), { attributes: true, attributeFilter: ['hidden'] });
}
$('helpBtn').onclick = () => openHelp();
// ── язык интерфейса: RU / ENG
function setUiLang(l) {
  I18N.setLang(l);
  try { api.setCfg({ lang: I18N.lang }); } catch { /* */ }
  out('lang', { lang: I18N.lang });
  if (helpShow) helpShow();
}
$('langBtn').onclick = () => setUiLang(I18N.lang === 'en' ? 'ru' : 'en');

// ───────────────────────── самопроверка (команды из главного процесса) ─────────────────────────
const SELFTEST = {
  state: () => ({ cat: !!CAT, tabs: [...document.querySelectorAll('#tabs button')].map((b) => b.textContent.trim()), errs: window.__errs.slice() }),
  modes: () => { for (const m of ['slides', 'merge', 'queue', 'player', 'convert']) setMode(m); return S.mode; },
  async lang() {
    const tabs = () => [...document.querySelectorAll('#tabs button .tl')].map((b) => b.textContent.trim()).join(', ');
    setUiLang('en'); await new Promise((r) => setTimeout(r, 300));
    const en = tabs(), cyr = [...document.querySelectorAll('.topbar, #listCol, #settingsCol')].map((e) => e.innerText).join(' ').match(/[А-Яа-яЁё][^\n]{0,30}/g);
    setUiLang('ru'); await new Promise((r) => setTimeout(r, 300));
    return { en, cyr: cyr ? cyr.filter((x) => !/Тест клип|out /.test(x)).slice(0, 3).join(' / ') : '', ru: tabs() };
  },
  // добавленный ролик не запускается сам; PNG с прозрачностью — неподвижный клип в конвертации
  async still(clip, png) {
    setMode('convert'); S.convert.items = []; S.convert.sel = null; renderList();
    const wait = async () => { for (let i = 0; i < 100 && !(S.convert.items[0] && S.convert.items[0].info); i++) await new Promise((r) => setTimeout(r, 100)); };
    await addPaths([clip]); await wait(); await new Promise((r) => setTimeout(r, 1200));
    const r = { autoplay: !vid.paused, shownClip: V.item && V.item.path === clip };
    try { const w = await api.wave(clip, 3); r.wave = w ? { n: w.length, max: Math.max(...w), quiet: w.filter((x) => x < 0.01).length } : null; } catch (e) { r.wave = { err: e.message }; }
    r.waveShown = !!document.querySelector('#timeline.wave');
    S.convert.items = []; S.convert.sel = null; renderList();
    await addPaths([png]); await wait(); await new Promise((r) => setTimeout(r, 400));
    const it = S.convert.items[0];
    Object.assign(r, { mode: S.mode, n: S.convert.items.length, isImage: !!(it && it.info && it.info.isImage), dur: it && it.info && it.info.duration, alpha: !!(it && it.info && it.info.alpha), kind: V.kind });
    if (!it || !it.info) return r;
    it.outName = 'out PNG still';
    it.settings = fixSettings(Object.assign(clone(CAT.DEFAULT_SETTINGS), { codec: 'hap', variant: 'hap_alpha', stillDur: 2 }));
    stillInfo(it);
    enqueueConvert();
    for (let i = 0; i < 400 && S.queue.some((j) => j.status === 'wait' || j.status === 'run'); i++) await new Promise((r) => setTimeout(r, 250));
    const j = S.queue.find((x) => x.output && /out PNG still/.test(x.output));
    r.job = j ? { st: j.status, out: j.output, err: j.error || '' } : null;
    S.queue = S.queue.filter((x) => x !== j); S.convert.items = []; S.convert.sel = null;
    // склейка: ролик + PNG (5 с)
    setMode('merge'); S.merge.items = []; S.merge.sel = null; renderList();
    await addPaths([clip, png]);
    for (let i = 0; i < 100 && !(S.merge.items.length === 2 && S.merge.items.every((x) => x.info)); i++) await new Promise((ok) => setTimeout(ok, 100));
    const mp = S.merge.items.find((x) => x.path === png);
    r.merge = { n: S.merge.items.length, still: !!(mp && mp.info && mp.info.isImage), dur: mp && mp.info && mp.info.duration };
    if (mp) { selectItem(mp.id, true); await new Promise((ok) => setTimeout(ok, 300)); const fb = document.querySelector('.frame-box'); r.merge.checker = !!fb && /conic|checker/.test(fb.style.background + getComputedStyle(fb).backgroundImage); }
    S.merge.settings = fixSettings(Object.assign(clone(CAT.DEFAULT_SETTINGS), { codec: 'h264', variant: 'high', speed: 'veryfast' }));
    S.merge.outName = 'out merge PNG';
    enqueueMerge();
    for (let i = 0; i < 400 && S.queue.some((x) => x.status === 'wait' || x.status === 'run'); i++) await new Promise((ok) => setTimeout(ok, 250));
    const mj = S.queue.find((x) => x.output && /out merge PNG/.test(x.output));
    r.mergeJob = mj ? { st: mj.status, out: mj.output, err: mj.error || '' } : null;
    S.queue = S.queue.filter((x) => x !== mj); S.merge.items = []; S.merge.sel = null;
    // из картинок: прозрачный фон по умолчанию
    r.slidesBg = S.slides.cfg.bg;
    // плеер: PNG на шахматке
    setMode('player'); const L0 = curList(); const keep = L0.items.slice();
    await addPaths([png], 'player');
    for (let i = 0; i < 50 && !L0.items.some((x) => x.path === png && x.info); i++) await new Promise((ok) => setTimeout(ok, 100));
    const pi = L0.items.findIndex((x) => x.path === png);
    if (pi >= 0) { playIndex(pi); await new Promise((ok) => setTimeout(ok, 300)); const fb = document.querySelector('.frame-box'); r.player = { kind: V.kind, checker: !!fb && /conic|checker/.test(fb.style.background + getComputedStyle(fb).backgroundImage) }; stopPlay(); }
    L0.items = keep; renderList(); setMode('convert');
    return r;
  },
  async convert(clip, specs) {
    S.parallel = '2';
    await addPaths([clip], 'convert');
    for (let i = 0; i < 100 && !(S.convert.items[0] && S.convert.items[0].info); i++) await new Promise((r) => setTimeout(r, 100));
    const base = S.convert.items[0];
    if (!base || !base.info) throw new Error('файл не добавился в список');
    S.convert.items = specs.map(([n, st], i) => Object.assign(clone(base), { id: 'st' + i, outName: 'out ' + n, checked: true,
      settings: fixSettings(Object.assign(clone(CAT.DEFAULT_SETTINGS), st, { size: Object.assign(clone(CAT.DEFAULT_SETTINGS.size), st.size || {}), crop: Object.assign({ l: 0, t: 0, r: 0, b: 0 }, st.crop || {}) })) }));
    enqueueConvert();
    for (let i = 0; i < 1600 && S.queue.some((j) => j.status === 'wait' || j.status === 'run'); i++) await new Promise((r) => setTimeout(r, 250));
    await new Promise((r) => setTimeout(r, 2000));
    return { jobs: S.queue.map((j) => ({ t: j.title, st: j.status, out: j.output, err: j.error || '' })), player: S.queue.filter((j) => j.output && S.player.lists.some((L) => L.items.some((x) => x.path === j.output))).length };
  },
  async upd() { const keep = APP_VER; APP_VER = '0.0.1'; try { const u = await fetchUpd(); return u ? { ver: u.ver, name: u.name, kind: u.kind, sha: !!u.sha256 } : { err: 'выпуск не найден' }; } finally { APP_VER = keep; } },
  // выход: открыть так же, как из меню (без вопроса про свой экран)
  async outOpen() { const ds = await api.displays(); const d = ds.find((x) => x.primary) || ds[0]; const r = await api.openOutput(d.id, { fit: 'contain' }); if (r.ok) { S.out.open = true; S.out.display = d.id; S.out.info = d; updateOutBtn(); } return r.ok; },
  // плейлист из нескольких роликов: запуск первого, дальше плеер идёт сам
  async playlist(files) {
    setMode('player'); const p = S.player;
    p.items = []; p.idx = -1; p.sel = null; renderList();
    await addPaths(files, 'player', { autoplay: false });
    p.loop = 'all'; p.auto = true; p.gap = 0;
    playIndex(0); return p.items.length;
  },
  now: () => ({ key: outKey(), idx: S.player.idx, playing: !vid.paused, t: vid.currentTime }),
  stop: () => { stopPlay(); return { idx: S.player.idx, playing: !vid.paused, t: vid.currentTime }; },
  // запустить ролик в плеере программы (как двойной клик) и вернуть ключ того, что в просмотре
  // повтор ролика: идёт по кругу сам, без события «конец»
  async playLoop(file) {
    setMode('player'); S.player.auto = false; S.player.loop = 'one'; this._ended = 0; this._loopFile = file;
    // считаем «конец» только у проверяемого ролика (предыдущий может доиграть, пока открывается этот)
    if (!this._endHook) { this._endHook = true; vid.addEventListener('ended', () => { if (outKey() === SELFTEST._loopFile) SELFTEST._ended++; }); }
    await addPaths([file], 'player', { autoplay: true }); await new Promise((r) => setTimeout(r, 400));
    return { key: outKey(), loop: vid.loop, playing: !vid.paused };
  },
  // звук при запуске выключен; проект: сохранить → сбросить → открыть — всё на месте; общий сетап для отмеченных
  async project(files) {
    const W = (ms) => new Promise((r) => setTimeout(r, ms));
    const r = { soundOffAtStart: !S.sound && (VU.master ? VU.master.gain.value <= OFF * 1.01 : vEl.muted) };
    clearProject(); setMode('convert');
    await addPaths(files, 'convert'); await W(300);
    const its = S.convert.items; if (its.length < 2) return Object.assign(r, { err: 'мало файлов' });
    // общий сетап: меняем кодек у первого — второй получает то же
    its[1].checked = true; its[0].checked = true; S.convert.group = true; selectItem(its[0].id, true); renderSettings();
    its[0].settings.codec = 'prores'; fixSettings(its[0].settings);
    const marked = its.filter((x) => x.checked !== false);
    for (const x of marked) if (x !== its[0]) x.settings = clone(its[0].settings); // как делает ch() в общем режиме
    r.groupOk = its[1].settings.codec === 'prores';
    its[1].checked = false; its[0].trim = { in: 0.5, out: 1.5, cuts: [] }; its[0].outName = 'проверка проекта';
    await addPaths([files[0]], 'merge'); S.merge.outName = 'Склейка-тест';
    await addPaths([files[1]], 'player', { autoplay: false, list: S.player.lists[0] }); S.player.lists[0].name = 'Эфир-тест';
    const d = JSON.parse(JSON.stringify(projectData()));
    clearProject(); r.cleared = projectEmpty();
    await openProjectFile({ ok: true, file: '', name: 'тест', data: d, missing: 0 }); await W(300);
    const c = S.convert.items;
    r.restored = c.length === 2 && c[0].outName === 'проверка проекта' && c[0].trim.in === 0.5 && c[0].trim.out === 1.5 && c[1].checked === false && c[1].settings.codec === 'prores'
      && S.merge.items.length === 1 && S.merge.outName === 'Склейка-тест' && S.player.lists[0].name === 'Эфир-тест' && S.player.lists[0].items.length === 1;
    r.detail = `файлов ${c.length}, имя «${c[0] && c[0].outName}», обрезка ${c[0] && c[0].trim.in}–${c[0] && c[0].trim.out}, склейка ${S.merge.items.length}, плейлист «${S.player.lists[0].name}» ${S.player.lists[0].items.length}`;
    clearProject();
    return r;
  },
  loopDone() { const r = { ended: this._ended || 0, loop: vid.loop, playing: !vid.paused }; S.player.loop = 'off'; applyLoop(); return r; },
  async playOnly(file) { setMode('player'); S.player.auto = false; S.player.loop = 'off'; await addPaths([file], 'player', { autoplay: true }); await new Promise((r) => setTimeout(r, 400)); return { key: outKey(), playing: !vid.paused }; },
  // плеер: файл с диска запускается сразу, идёт вперёд, ×2 и назад
  async play(file) {
    const W = (ms) => new Promise((r) => setTimeout(r, ms));
    setMode('player');
    const t0 = performance.now();
    await addPaths([file], 'player', { autoplay: true });
    let start = 0;
    for (let i = 0; i < 100; i++) { if (!vid.paused && vid.currentTime > 0.05) { start = Math.round(performance.now() - t0); break; } await W(50); }
    const r = { backend: vid.backend, start, err: '' };
    if (!start) { r.err = 'не запустилось само'; return r; }
    const a = vid.currentTime; await W(600); r.fwd = +(vid.currentTime - a).toFixed(2);
    vid.playbackRate = 2; await W(200); const b = vid.currentTime; await W(500); r.x2 = +(vid.currentTime - b).toFixed(2);
    vid.playbackRate = 1;
    vid.pause();
    r.frames = vid.backend === 'ff' ? FP.framesDrawn : -1;
    r.gpu = !!FP.gpu; r.dxt = !!FP.s3tc; r.rgtc = !!FP.rgtc; r.decoder = FP.decoder || "";
    return r;
  },
};
if (api.onSelftest) api.onSelftest(async ({ id, fn, args }) => {
  let r;
  try { r = { ok: true, v: await SELFTEST[fn](...(args || [])) }; } catch (e) { r = { ok: false, err: String(e && e.stack || e) }; }
  api.selftestReply(Object.assign({ id }, r));
});

// ───────────────────────── запуск ─────────────────────────
(async function boot() {
  const r = await api.init();
  CAT = r.catalog; CAPS = r.caps; USER_PRESETS = r.presets || []; PLATFORM = r.platform; window.__ver = r.version;
  document.body.classList.add(PLATFORM);
  const pl = store.get('player', null); if (pl) { for (const k of ['loop', 'auto', 'gap']) if (pl[k] != null) S.player[k] = pl[k]; }
  try { api.setCfg({ lang: I18N.lang }); } catch { /* */ } // главному процессу — для системных окон и меню
  Object.assign(S.ndi, store.get('ndi', {})); if (S.ndi.name === 'NAlley') S.ndi.name = 'VLP'; /* программа переименована */ { const so = store.get('out', {}) || {}; S.out.fit = so.fit || 'contain'; S.out.rect = so.rect || null; }
  S.parallel = store.get('parallel', 'auto');
  const ps = $('parallelSel');
  ps.append(h('option', { value: 'auto' }, 'Авто — по нагрузке'), ...[1, 2, 3, 4, 6, 8].map((n) => h('option', { value: String(n) }, n === 1 ? '1 — по очереди' : String(n))));
  ps.value = String(S.parallel);
  ps.onchange = () => { S.parallel = ps.value; store.set('parallel', S.parallel); pump(); };
  if (!CAPS.ok) modal((box) => box.append(h('h2', {}, 'Не найден ffmpeg'), h('p', {}, CAPS.error), h('p', { class: 'dim' }, 'Обычно ffmpeg встроен в программу. Если вы запускаете из исходников — положите ffmpeg в папку vendor/ffmpeg или укажите их через ⚙.')));
  setSound(false); updProjBtn(); // звук при запуске всегда выключен
  renderList(); renderSettings(); V.drawTimeline();
  try { FP.opt.server = api.frameServer ? await api.frameServer() : null; } catch { FP.opt.server = null; }
  { const rt = store.get('rate', 1); if (rt !== 1) { vid.playbackRate = rt; $('speedSel').value = String(rt); } }
  restorePlaylists().catch(() => {});
  APP_VER = r.version || '0.0.0'; verUi();
  setTimeout(() => pollUpdate(true, true), 3000);
  setInterval(() => pollUpdate(true), 3e5);
  window.addEventListener('focus', () => pollUpdate(false));
  document.addEventListener('visibilitychange', () => { if (!document.hidden) pollUpdate(false); });
})();
