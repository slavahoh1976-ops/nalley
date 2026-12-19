'use strict';
// Окно видеовыхода: показывает то же, что окно просмотра, и подстраивается под его время.
let v = document.getElementById('v'); // текущая дека (меняется местами со второй при переходе)
const frame = document.getElementById('frame');
const black = document.getElementById('black');
const test = document.getElementById('test');
const label = document.getElementById('label');
let fit = 'contain';
let pendingSeek = null;
let rateBase = 1;
let wantPlay = false;
let loopOn = false; // ролик идёт по кругу (бесшовный повтор)
let curKey = '', askT = 0; // какой ролик сейчас на выходе (путь файла или адрес)
const NDI = new URLSearchParams(location.search).get('ndi') === '1';
// NDI с альфа-каналом: фон окна прозрачный, прозрачные места уходят в NDI прозрачными (иначе — на чёрном)
const NDI_ALPHA = NDI && new URLSearchParams(location.search).get('alpha') === '1';
if (NDI_ALPHA) { document.documentElement.style.background = 'transparent'; document.body.style.background = 'transparent'; }
// Звук в NDI: и встроенный декодер, и движок VLP подключаются к одному узлу захвата
let actx = null, capture = null;
function ndiAudio() {
  if (actx) return capture;
  try {
    actx = new AudioContext({ sampleRate: 48000 });
    const proc = actx.createScriptProcessor(1024, 2, 2);
    const mute = actx.createGain(); mute.gain.value = 0;
    proc.connect(mute); mute.connect(actx.destination);
    proc.onaudioprocess = (e) => {
      const ib = e.inputBuffer, n = ib.length, ch = ib.numberOfChannels;
      const out = new Float32Array(n * ch);
      if (soundOn) for (let c = 0; c < ch; c++) out.set(ib.getChannelData(c), c * n); // звук выключен в программе — в NDI тишина
      window.api.ndiAudio({ sr: ib.sampleRate, ch, n, data: out });
    };
    capture = proc;
  } catch (err) { capture = null; }
  return capture;
}
if (NDI) {
  for (const el of [document.getElementById('v'), document.getElementById('v2')]) {
    el.muted = false;
    let wired = false;
    el.addEventListener('play', () => { if (wired) return; const cap = ndiAudio(); if (!cap) return; try { actx.createMediaElementSource(el).connect(cap); wired = true; } catch { /* */ } });
  }
}

let exact = null; // { w, h, x, y } — в пикселях экрана
let ffc = document.getElementById('ffc');
let FP = null, engine = 'native', srv = null;
// ── две деки: пока играет текущая, следующий ролик уже открыт во второй (первые кадры готовы)
const deckA = { v, ffc, FP: null }, deckB = { v: document.getElementById('v2'), ffc: document.getElementById('ffc2'), FP: null };
let cur = deckA;
const other = () => (cur === deckA ? deckB : deckA);
let sb = null;                       // подготовленный следующий ролик { key, engine, loop, deck }
let swapFrom = '', swapAt = 0;       // с какого ролика только что перешли (его запоздалые сообщения не нужны)
let syncOff = null, afterSwap = false; // после перехода: на сколько выход опережает программу (не подтягиваемся рывком)
async function ffFor(d) {
  if (!d.FP) {
    srv = srv || await window.api.frameServer();
    d.FP = new FFPlayer(d.ffc, { server: srv, audio: NDI ? 'node' : 'none', actx: NDI ? (ndiAudio(), actx) : undefined, audioNode: NDI ? capture : undefined });
    d.FP.addEventListener('ended', () => { if (d === cur) onEnded(); });
  }
  return d.FP;
}
async function ff() { FP = await ffFor(cur); return FP; }
for (const d of [deckA, deckB]) d.v.addEventListener('ended', () => { if (d === cur) onEnded(); });
function hideDeck(d) {
  d.v.pause(); d.v.removeAttribute('src'); d.v.load(); d.v.style.display = 'none'; d.v.style.visibility = '';
  if (d.FP) d.FP.destroy();
  d.ffc.style.display = 'none'; d.ffc.style.visibility = '';
}
async function preload(m) {
  if (sb) { hideDeck(sb.deck); sb = null; }
  if (!m.key) return; // следующего ролика нет — запасная дека пустая, переходить некуда
  const d = other(); hideDeck(d);
  const isFF = m.engine === 'ff' && !!m.info;
  d.v.style.zIndex = d.ffc.style.zIndex = '1';
  if (isFF) {
    const p = await ffFor(d);
    d.ffc.style.visibility = 'hidden'; d.ffc.style.display = 'block'; // скрыт, но с настоящим размером
    p.fit = fit === 'exact' ? 'fill' : fit; p.playbackRate = m.rate || 1; p.reverse = false;
    p.load(m.info); p.loop = !!m.loop; p.prime();
  } else {
    d.v.style.visibility = 'hidden'; d.v.style.display = '';
    d.v.loop = !!m.loop; d.v.defaultPlaybackRate = m.rate || 1; d.v.src = m.url || ''; d.v.load();
    // «прогрев» декодера: запускаем без звука и сразу ставим на первый кадр — потом пуск мгновенный
    // (если к концу прогрева деку уже включили в эфир — не трогаем её)
    const warm = () => { d.v.removeEventListener('loadeddata', warm); if (d === cur) return; const mu = d.v.muted; d.v.muted = true; d.v.play().then(() => { if (d === cur) { d.v.muted = mu; return; } d.v.pause(); d.v.currentTime = 0; d.v.muted = mu; }).catch(() => { d.v.muted = mu; }); };
    d.v.addEventListener('loadeddata', warm);
  }
  applyFit();
  sb = { key: m.key || '', engine: isFF ? 'ff' : 'native', loop: !!m.loop, deck: d };
}
// мгновенная смена дек: новая сразу идёт, старая гасится, когда новая уже показала кадр
function swap() {
  if (!sb) return false;
  const d = sb.deck, old = cur;
  d.v.style.zIndex = d.ffc.style.zIndex = '2'; old.v.style.zIndex = old.ffc.style.zIndex = '1';
  if (sb.engine === 'ff') { d.ffc.style.visibility = 'visible'; d.FP.go(); }
  else { d.v.style.visibility = 'visible'; d.v.play().catch(() => {}); }
  swapFrom = curKey; swapAt = Date.now(); syncOff = null; afterSwap = true;
  cur = d; v = d.v; ffc = d.ffc; FP = d.FP; engine = sb.engine; curKey = sb.key; loopOn = sb.loop; sb = null;
  frame.style.display = 'none'; wantPlay = true; pendingSeek = null;
  requestAnimationFrame(() => requestAnimationFrame(() => { if (old !== cur && !(sb && sb.deck === old)) hideDeck(old); }));
  return true;
}
// ролик на выходе закончился — если следующий готов, переходим сами, не дожидаясь программы
function onEnded() { if (sb) swap(); }
// встроенный плеер сообщает «конец» с опозданием — переходим, когда остаётся последний кадр
(function watchEnd() {
  if (sb && engine === 'native' && !loopOn && !v.paused && v.duration > 0 && v.currentTime >= v.duration - 0.05) swap();
  requestAnimationFrame(watchEnd);
})();
const media = () => (engine === 'ff' && FP ? FP : v);
// что на самом деле играет выход (для самопроверки): файл движка VLP или адрес встроенного декодера
function nowPlaying() { const x = media(); return engine === 'ff' ? { engine, path: FP && FP.info ? FP.info.path : '', t: FP ? FP.currentTime : 0, frames: FP ? FP.framesDrawn : 0, loop: !!(FP && FP.loop), paused: !FP || FP.paused } : { engine, src: v.currentSrc || '', t: v.currentTime, frames: -1, loop: v.loop, paused: v.paused }; }
function applyFit() {
  if (test.style.display === 'block') setTimeout(drawTest, 0);
  const im = frame.querySelector('img');
  if (fit === 'exact' && exact) {
    // точный размер и положение от левого верхнего угла (пиксели экрана → CSS)
    const k = window.devicePixelRatio || 1;
    const st = { left: exact.x / k + 'px', top: exact.y / k + 'px', width: exact.w / k + 'px', height: exact.h / k + 'px', right: 'auto', bottom: 'auto', objectFit: 'fill' };
    for (const d of [deckA, deckB]) { Object.assign(d.v.style, st); Object.assign(d.ffc.style, st); if (d.FP) { d.FP.fit = 'fill'; d.FP._redraw(); } }
    Object.assign(im.style, st); im.style.position = 'absolute';
  } else {
    for (const el of [deckA.v, deckB.v, im, deckA.ffc, deckB.ffc]) { el.style.left = el.style.top = el.style.right = el.style.bottom = ''; el.style.width = el.style.height = ''; el.style.objectFit = fit; }
    deckA.ffc.style.width = deckA.ffc.style.height = deckB.ffc.style.width = deckB.ffc.style.height = '100%';
    for (const d of [deckA, deckB]) if (d.FP) { d.FP.fit = fit; d.FP._redraw(); }
    im.style.position = '';
  }
}
function showLabel(text, ms = 2500) {
  label.textContent = text; label.style.opacity = 1;
  clearTimeout(showLabel.t); showLabel.t = setTimeout(() => { label.style.opacity = 0; }, ms);
}
// Тестовая таблица — временная замена сигнала: стоит там же и такого же размера, как картинка
// (в режиме «Точно» — по заданным ширине/высоте и смещению), и подписана настоящим разрешением в пикселях.
function drawTest() {
  const k = window.devicePixelRatio || 1;
  const OW = Math.round(window.innerWidth * k), OH = Math.round(window.innerHeight * k);
  const ex = fit === 'exact' && exact;
  const W = test.width = ex ? Math.max(1, Math.round(exact.w)) : OW;
  const H = test.height = ex ? Math.max(1, Math.round(exact.h)) : OH;
  Object.assign(test.style, ex
    ? { left: exact.x / k + 'px', top: exact.y / k + 'px', width: exact.w / k + 'px', height: exact.h / k + 'px', right: 'auto', bottom: 'auto' }
    : { left: '0', top: '0', width: '100%', height: '100%', right: '', bottom: '' });
  const c = test.getContext('2d');
  const bars = ['#c0c0c0', '#c0c000', '#00c0c0', '#00c000', '#c000c0', '#c00000', '#0000c0'];
  bars.forEach((col, i) => { c.fillStyle = col; c.fillRect(i * W / 7, 0, W / 7 + 1, H * 0.67); });
  for (let i = 0; i < 16; i++) { const g = Math.round(255 * i / 15); c.fillStyle = `rgb(${g},${g},${g})`; c.fillRect(i * W / 16, H * 0.67, W / 16 + 1, H * 0.33); }
  c.strokeStyle = 'rgba(255,255,255,.6)'; c.lineWidth = 1;
  const step = Math.max(16, Math.round(Math.min(W, H) / 12));
  for (let x = 0.5; x < W; x += step) { c.beginPath(); c.moveTo(x, 0); c.lineTo(x, H); c.stroke(); }
  for (let y = 0.5; y < H; y += step) { c.beginPath(); c.moveTo(0, y); c.lineTo(W, y); c.stroke(); }
  c.strokeStyle = '#fff'; c.lineWidth = Math.max(2, Math.round(Math.min(W, H) / 270)); c.strokeRect(c.lineWidth / 2, c.lineWidth / 2, W - c.lineWidth, H - c.lineWidth);
  c.beginPath(); c.arc(W / 2, H / 2, Math.min(W, H) * 0.4, 0, Math.PI * 2); c.stroke();
  c.beginPath(); c.moveTo(0, 0); c.lineTo(W, H); c.moveTo(W, 0); c.lineTo(0, H); c.stroke();
  const fs1 = Math.max(12, Math.round(Math.min(H * 0.07, W * 0.045))), fs2 = Math.max(10, Math.round(fs1 * 0.42));
  const lines2 = [T(ex ? `смещение ${Math.round(exact.x)}, ${Math.round(exact.y)} · выход ${OW} × ${OH}` : NDI ? 'NDI' : 'выход на экран')];
  c.font = `600 ${fs1}px sans-serif`;
  const bw = Math.min(W * 0.9, Math.max(c.measureText(`${W} × ${H}`).width, (c.font = `500 ${fs2}px sans-serif`, c.measureText(lines2[0]).width)) + fs1 * 1.2);
  const bh = fs1 * 1.25 + fs2 * 1.6;
  c.fillStyle = 'rgba(0,0,0,.78)'; c.fillRect(W / 2 - bw / 2, H / 2 - bh / 2, bw, bh);
  c.textAlign = 'center'; c.textBaseline = 'middle';
  c.fillStyle = '#fff'; c.font = `600 ${fs1}px sans-serif`; c.fillText(`${W} × ${H}`, W / 2, H / 2 - fs2 * 0.6);
  c.fillStyle = '#39cfe2'; c.font = `500 ${fs2}px sans-serif`; c.fillText(lines2[0], W / 2, H / 2 + fs1 * 0.55);
}

let soundOn = false; // общий выключатель звука программы; при запуске выключен
window.api.onOutputCmd((m) => {
  switch (m.type) {
    case 'sound': soundOn = !!m.on; break;
    case 'init': fit = m.fit || 'contain'; exact = m.rect || null; applyFit(); showLabel(m.label || 'Видеовыход'); break;
    case 'preload': preload(m); break;
    case 'load':
      // программа перешла на подготовленный ролик раньше, чем он закончился здесь, — меняем деки сразу
      if (m.key && sb && m.key === sb.key) { swap(); break; }
      // выход уже сам перешёл на этот ролик — не перезапускаем
      if (m.advance && m.key && m.key === curKey) break;
      // запоздалый ответ про ролик, с которого только что перешли
      if (m.resync && m.key && m.key === swapFrom && Date.now() - swapAt < 4000) break;
      if (sb) { hideDeck(sb.deck); sb = null; }
      syncOff = null; afterSwap = false;
      frame.style.display = 'none';
      wantPlay = !!m.autoplay; pendingSeek = m.t || 0; curKey = m.key || ''; loopOn = !!m.loop; v.loop = loopOn;
      if (m.engine === 'ff' && m.info) {
        engine = 'ff'; v.pause(); v.removeAttribute('src'); v.load(); v.style.display = 'none'; ffc.style.display = 'block';
        ff().then((p) => {
          p.fit = fit === 'exact' ? 'fill' : fit; p.playbackRate = m.rate || 1; p.reverse = !!m.reverse;
          p.load(m.info); p.loop = loopOn; if (pendingSeek) p.currentTime = pendingSeek; pendingSeek = null;
          if (wantPlay) p.play();
        });
      } else {
        engine = 'native'; if (FP) FP.destroy(); ffc.style.display = 'none'; v.style.display = '';
        v.defaultPlaybackRate = m.rate || 1; v.src = m.url || '';
      }
      break;
    case 'image': {
      curKey = 'img:' + (m.url || '');
      media().pause(); v.style.display = 'none'; ffc.style.display = 'none';
      frame.style.display = 'block';
      frame.style.background = m.bg === 'transparent' ? (NDI_ALPHA ? 'transparent' : '#000') : (m.bg || '#000');
      const im = frame.querySelector('img');
      im.src = m.url;
      im.style.objectFit = { fit: 'contain', fill: 'cover', stretch: 'fill' }[m.fit] || 'contain';
      applyFitIfExact();
      break;
    }
    case 'play': { const x = media(); if (m.t != null && Math.abs(x.currentTime - m.t) > 0.1) x.currentTime = m.t; wantPlay = true; const r = x.play(); if (r && r.catch) r.catch(() => {}); break; }
    case 'pause': { const x = media(); wantPlay = false; x.pause(); if (m.t != null) x.currentTime = m.t; break; }
    case 'loop': loopOn = !!m.on; v.loop = loopOn; if (FP) FP.loop = loopOn; break;
    case 'seek': { syncOff = null; afterSwap = false; const x = media(); if (Math.abs(x.currentTime - m.t) > 0.04) x.currentTime = m.t; break; }
    case 'rate': rateBase = m.rate || 1; if (engine === 'ff' && FP) FP.playbackRate = rateBase; else v.playbackRate = rateBase; break;
    case 'reverse': if (engine === 'ff' && FP) FP.reverse = m.on; break;
    case 'sync': {
      // программа играет другой ролик — просим прислать его (выход всегда повторяет просмотр программы)
      if (m.key && m.key === swapFrom && Date.now() - swapAt < 4000) break; // программа ещё доигрывает прошлый ролик
      if (m.key && m.key !== curKey) { if (Date.now() - askT > 1000) { askT = Date.now(); window.api.outputState({ need: 'load', key: m.key }); } break; }
      // по кругу: «конец» и «начало» — соседние места, разницу считаем через стык
      const wrap0 = (d, D) => (loopOn && D > 0 ? (d > D / 2 ? d - D : d < -D / 2 ? d + D : d) : d);
      // после бесшовного перехода программа начала ролик чуть позже выхода — запоминаем этот сдвиг и не дёргаем картинку
      const wrap = (d, D) => { const w = wrap0(d, D); if (afterSwap) { if (syncOff == null && Math.abs(w) < 1.5) syncOff = w; if (syncOff != null) return wrap0(w - syncOff, D); } return w; };
      if (engine === 'ff' && FP) {
        // движок VLP перезапускает поток при перемотке, поэтому подтягиваемся только при заметном расхождении
        if (Math.abs(wrap(m.t - FP.currentTime, FP.duration)) > 0.3) FP.currentTime = m.t;
        if (m.playing && FP.paused) FP.play();
        break;
      }
      const d = wrap(m.t - v.currentTime, v.duration);
      if (Math.abs(d) > 0.4) { v.currentTime = m.t + 0.05; v.playbackRate = rateBase; }
      else if (Math.abs(d) > 0.04) v.playbackRate = rateBase * (d > 0 ? 1.05 : 0.95);
      else v.playbackRate = rateBase;
      if (m.playing && v.paused) v.play().catch(() => {});
      break;
    }
    case 'fit': fit = m.fit; exact = m.rect || exact; applyFit(); break;
    case 'black': black.classList.toggle('on', !!m.on); break;
    case 'lang': I18N.setLang(m.lang); if (test.style.display === 'block') drawTest(); break;
    case 'test': test.style.display = m.on ? 'block' : 'none'; if (m.on) { label.style.opacity = 0; drawTest(); } break;
    case 'clear': if (sb) { hideDeck(sb.deck); sb = null; } curKey = ''; v.removeAttribute('src'); v.load(); if (FP) FP.destroy(); frame.style.display = 'none'; break;
  }
});
for (const el of [deckA.v, deckB.v]) el.addEventListener('loadedmetadata', () => {
  if (el !== v) return; // вторая дека готовится молча
  if (pendingSeek) v.currentTime = pendingSeek;
  pendingSeek = null;
  if (wantPlay) v.play().catch(() => {});
});
function applyFitIfExact() { if (fit === 'exact') applyFit(); }
window.addEventListener('resize', () => { if (test.style.display === 'block') drawTest(); });
if (!NDI) window.addEventListener('keydown', (e) => { if (e.key === 'Escape' || ((e.ctrlKey || e.metaKey) && e.shiftKey && e.code === 'KeyD')) window.close(); });
