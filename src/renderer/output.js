'use strict';
// Окно видеовыхода: показывает то же, что окно просмотра, и подстраивается под его время.
const v = document.getElementById('v');
const frame = document.getElementById('frame');
const black = document.getElementById('black');
const test = document.getElementById('test');
const label = document.getElementById('label');
let fit = 'contain';
let pendingSeek = null;
let wantPlay = false;
const NDI = new URLSearchParams(location.search).get('ndi') === '1';
if (NDI) {
  // в NDI-окне звук не играет в колонки, а уходит в сеть вместе с картинкой
  v.muted = false;
  let ctx = null;
  const startAudio = () => {
    if (ctx) return;
    try {
      ctx = new AudioContext({ sampleRate: 48000 });
      const src = ctx.createMediaElementSource(v);
      const proc = ctx.createScriptProcessor(1024, 2, 2);
      const mute = ctx.createGain(); mute.gain.value = 0;
      src.connect(proc); proc.connect(mute); mute.connect(ctx.destination);
      proc.onaudioprocess = (e) => {
        const ib = e.inputBuffer, n = ib.length, ch = ib.numberOfChannels;
        const out = new Float32Array(n * ch);
        for (let c = 0; c < ch; c++) out.set(ib.getChannelData(c), c * n);
        window.api.ndiAudio({ sr: ib.sampleRate, ch, n, data: out });
      };
    } catch (err) { /* без звука */ }
  };
  v.addEventListener('play', startAudio);
}

let exact = null; // { w, h, x, y } — в пикселях экрана
function applyFit() {
  const im = frame.querySelector('img');
  if (fit === 'exact' && exact) {
    // точный размер и положение от левого верхнего угла (пиксели экрана → CSS)
    const k = window.devicePixelRatio || 1;
    const st = { left: exact.x / k + 'px', top: exact.y / k + 'px', width: exact.w / k + 'px', height: exact.h / k + 'px', right: 'auto', bottom: 'auto', objectFit: 'fill' };
    Object.assign(v.style, st); Object.assign(im.style, st); im.style.position = 'absolute';
  } else {
    for (const el of [v, im]) { el.style.left = el.style.top = el.style.right = el.style.bottom = ''; el.style.width = el.style.height = ''; el.style.objectFit = fit; }
    im.style.position = '';
  }
}
function showLabel(text, ms = 2500) {
  label.textContent = text; label.style.opacity = 1;
  clearTimeout(showLabel.t); showLabel.t = setTimeout(() => { label.style.opacity = 0; }, ms);
}
function drawTest() {
  const W = test.width = window.innerWidth * devicePixelRatio;
  const H = test.height = window.innerHeight * devicePixelRatio;
  const c = test.getContext('2d');
  const bars = ['#c0c0c0', '#c0c000', '#00c0c0', '#00c000', '#c000c0', '#c00000', '#0000c0'];
  bars.forEach((col, i) => { c.fillStyle = col; c.fillRect(i * W / 7, 0, W / 7 + 1, H * 0.67); });
  for (let i = 0; i < 16; i++) { const g = Math.round(255 * i / 15); c.fillStyle = `rgb(${g},${g},${g})`; c.fillRect(i * W / 16, H * 0.67, W / 16 + 1, H * 0.33); }
  c.strokeStyle = 'rgba(255,255,255,.6)'; c.lineWidth = 1;
  const step = Math.max(16, Math.round(Math.min(W, H) / 12));
  for (let x = 0.5; x < W; x += step) { c.beginPath(); c.moveTo(x, 0); c.lineTo(x, H); c.stroke(); }
  for (let y = 0.5; y < H; y += step) { c.beginPath(); c.moveTo(0, y); c.lineTo(W, y); c.stroke(); }
  c.strokeStyle = '#fff'; c.lineWidth = 4; c.strokeRect(2, 2, W - 4, H - 4);
  c.beginPath(); c.arc(W / 2, H / 2, Math.min(W, H) * 0.4, 0, Math.PI * 2); c.stroke();
  c.beginPath(); c.moveTo(0, 0); c.lineTo(W, H); c.moveTo(W, 0); c.lineTo(0, H); c.stroke();
  c.fillStyle = 'rgba(0,0,0,.75)'; c.fillRect(W / 2 - W * 0.17, H / 2 - H * 0.07, W * 0.34, H * 0.14);
  c.fillStyle = '#fff'; c.font = `600 ${Math.round(H * 0.06)}px sans-serif`; c.textAlign = 'center'; c.textBaseline = 'middle';
  c.fillText(`${Math.round(W)} × ${Math.round(H)}`, W / 2, H / 2);
}

window.api.onOutputCmd((m) => {
  switch (m.type) {
    case 'init': fit = m.fit || 'contain'; exact = m.rect || null; applyFit(); showLabel(m.label || 'Видеовыход'); break;
    case 'load':
      frame.style.display = 'none'; v.style.display = '';
      wantPlay = !!m.autoplay; pendingSeek = m.t || 0;
      v.src = m.url;
      break;
    case 'image': {
      v.pause(); v.style.display = 'none';
      frame.style.display = 'block';
      frame.style.background = m.bg === 'transparent' ? '#000' : (m.bg || '#000');
      const im = frame.querySelector('img');
      im.src = m.url;
      im.style.objectFit = { fit: 'contain', fill: 'cover', stretch: 'fill' }[m.fit] || 'contain';
      applyFitIfExact();
      break;
    }
    case 'play': if (m.t != null) v.currentTime = m.t; wantPlay = true; v.play().catch(() => {}); break;
    case 'pause': wantPlay = false; v.pause(); if (m.t != null) v.currentTime = m.t; break;
    case 'seek': if (Math.abs(v.currentTime - m.t) > 0.04) v.currentTime = m.t; break;
    case 'sync': {
      // мягкая подстройка: маленький разрыв — скоростью, большой — перемоткой
      const d = m.t - v.currentTime;
      if (Math.abs(d) > 0.4) { v.currentTime = m.t + 0.05; v.playbackRate = 1; }
      else if (Math.abs(d) > 0.04) v.playbackRate = d > 0 ? 1.05 : 0.95;
      else v.playbackRate = 1;
      if (m.playing && v.paused) v.play().catch(() => {});
      break;
    }
    case 'fit': fit = m.fit; exact = m.rect || exact; applyFit(); break;
    case 'black': black.classList.toggle('on', !!m.on); break;
    case 'test': test.style.display = m.on ? 'block' : 'none'; if (m.on) drawTest(); break;
    case 'clear': v.removeAttribute('src'); v.load(); frame.style.display = 'none'; break;
  }
});
v.addEventListener('loadedmetadata', () => {
  if (pendingSeek) v.currentTime = pendingSeek;
  pendingSeek = null;
  if (wantPlay) v.play().catch(() => {});
});
function applyFitIfExact() { if (fit === 'exact') applyFit(); }
window.addEventListener('resize', () => { if (test.style.display === 'block') drawTest(); });
if (!NDI) window.addEventListener('keydown', (e) => { if (e.key === 'Escape' || ((e.ctrlKey || e.metaKey) && e.shiftKey && e.code === 'KeyD')) window.close(); });
