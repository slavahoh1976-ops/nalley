// Скриншоты интерфейса в Chromium с подставным API (без Electron)
const { chromium } = require('/opt/npm-tools/node_modules/playwright');
const E = require('../src/engine/engine');
const path = require('path');
const T = '/tmp/konverter-test';
const catalog = { CODECS: E.CODECS, QUALITY_LEVELS: E.QUALITY_LEVELS, SPEEDS: E.SPEEDS, SIZE_PRESETS: E.SIZE_PRESETS, FPS_LIST: E.FPS_LIST, TRANSITIONS: E.TRANSITIONS, DEFAULT_SETTINGS: E.DEFAULT_SETTINGS, PRESETS: E.PRESETS };
const encoders = ['hap','prores_ks','libx264','libx265','libvpx-vp9','libsvtav1','qtrle','png','gif','dxv','h264_nvenc','hevc_nvenc'];
const mock = `
(() => {
  const subs = {}; const on = (ch) => (cb) => { (subs[ch] = subs[ch] || []).push(cb); return () => {}; };
  const emit = (ch, d) => (subs[ch] || []).forEach((f) => f(d));
  let jobN = 0;
  window.__emit = emit;
  window.api = {
    init: async () => ({ caps: { ok: true, ffmpeg: '/Applications/Конвертер.app/Contents/Resources/ffmpeg/ffmpeg', version: '9.0.2', encoders: ${JSON.stringify(encoders)}, hw: { h264: 'h264_nvenc', hevc: 'hevc_nvenc' }, cpus: 16 }, cfg: {}, platform: 'win32', version: '1.0.0', catalog: ${JSON.stringify(catalog)}, presets: [] }),
    recheck: async () => ({}), setCfg: async () => ({}), savePresets: async () => true,
    open: async () => [], chooseFolder: async () => null, expand: async (p) => p, pathOf: (f) => f.name,
    probe: async (p) => ({ path: p, name: p.split('/').pop(), size: 155e6, duration: 80, width: 1920, height: 1080, fps: 25, vcodec: 'h264', vcodecLong: 'H.264 / AVC', tag: 'avc1', hasAudio: true, url: 'file://${T}/clip.mp4', thumb: 'file://${T}/thumb.jpg' }),
    url: async (p) => 'file://' + p, proxy: async () => ({ ok: false }), renderPreview: async () => ({ ok: false, error: 'mock' }),
    startJob: async (s) => { setTimeout(() => emit('job:started', { id: s.id, output: '/x', width: 1920, height: 1080, warnings: [] }), 50); setTimeout(() => emit('job:progress', { id: s.id, pct: 0.42, fps: 211, speed: '8.4x', eta: 37 }), 120); },
    cancelJob: async () => true, showItem: async () => {}, openPath: async () => {},
    displays: async () => [{ id: 1, index: 1, label: 'Встроенный дисплей', w: 2560, h: 1600, primary: true, current: true, hz: 60 }, { id: 2, index: 2, label: 'NovaStar MCTRL4K', w: 3840, h: 2160, hz: 50 }],
    openOutput: async () => ({ ok: true }), closeOutput: async () => true, outputCmd: () => {}, outputState: () => {}, toggleFullscreen: () => {},
    onJobStarted: on('job:started'), onJobProgress: on('job:progress'), onJobDone: on('job:done'), onProxyProgress: on('proxy:progress'),
    onPreviewProgress: on('preview:progress'), onOutputCmd: on('output:cmd'), onOutputState: on('output:state'), onOutputClosed: on('output:closed'), onDisplaysChanged: on('displays:changed'),
  };
})();`;
(async () => {
  const browser = await chromium.launch({ args: ['--allow-file-access-from-files', '--autoplay-policy=no-user-gesture-required'] });
  const page = await browser.newPage({ viewport: { width: 1680, height: 980 } });
  const errors = [];
  page.on('pageerror', (e) => errors.push('pageerror: ' + e.message));
  page.on('console', (m) => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
  await page.addInitScript(mock);
  await page.goto('file://' + path.resolve(__dirname, '../src/renderer/index.html'));
  await page.waitForTimeout(500);
  const shot = (n) => page.screenshot({ path: `${T}/ui_${n}.png` });
  // конвертация: добавляем 3 файла
  await page.evaluate(() => addPaths(['/Users/slava/Видео/03. Логотип .mp4', '/Users/slava/Видео/Фон LED.mov', '/Users/slava/Видео/Интро.mp4']));
  await page.waitForTimeout(1200);
  // ставим обрезку и вырезку
  await page.evaluate(async () => { vid.currentTime = 6; await new Promise(r => setTimeout(r, 200)); setIn(); vid.currentTime = 8; await new Promise(r => setTimeout(r, 200)); setOut(); vid.currentTime = 7; });
  await page.evaluate(() => { const it = S.convert.items[0]; it.trim = { in: 6, out: 72, cuts: [{ start: 20, end: 31.5 }, { start: 50, end: 55 }] }; V.A = 60; V.B = 64; it.settings.codec = 'dxv'; it.settings.variant = 'dxt1'; afterTrim(); renderSettings(); vid.currentTime = 9; });
  await page.waitForTimeout(500); await shot('1_convert');
  await page.evaluate(() => { const it = S.convert.items[0]; it.settings.codec = 'h264'; it.settings.variant = 'high'; it.settings.size.mode = 'preset'; it.settings.size.preset = '1080x1920'; renderSettings(); refreshItem(it); });
  await page.waitForTimeout(200); await shot('2_convert_h264');
  await page.evaluate(() => { const it = S.convert.items[0]; it.settings.codec = 'dxv'; it.settings.variant = 'nqa'; renderSettings(); });
  await page.waitForTimeout(200);
  await page.locator('#settingsBody').screenshot({ path: `${T}/ui_3_dxv_blocked.png` });
  // слайдшоу
  await page.evaluate(() => setMode('slides'));
  await page.evaluate((list) => addPaths(list), [0,1,2,3].map((i) => `${T}/img ${i} 'кадр'.png`));
  await page.waitForTimeout(800); await shot('4_slides');
  // склейка
  await page.evaluate(() => setMode('merge'));
  await page.evaluate(() => addPaths(['/v/Клип 1.mp4', '/v/Клип 2.mov', '/v/Клип 3.mp4']));
  await page.waitForTimeout(1200);
  await page.evaluate(() => { S.merge.cfg.transition.enabled = true; renderSettings(); renderFoot(); });
  await shot('5_merge');
  // плеер + выход
  await page.evaluate(() => setMode('player'));
  await page.evaluate(() => addPaths(['/show/01 Открытие.mov', '/show/02 Ведущий.mp4', '/show/03 Награждение.mov']));
  await page.waitForTimeout(1200);
  await page.evaluate(() => playIndex(1));
  await page.waitForTimeout(600);
  await page.click('#outBtn'); await page.waitForTimeout(300);
  await shot('6_player_output');
  await page.evaluate(() => { document.getElementById('outMenu').hidden = true; toggleBig(true); });
  await page.waitForTimeout(400); await shot('7_big');
  await page.evaluate(() => { toggleBig(false); setMode('convert'); enqueueConvert(); setMode('queue'); });
  await page.waitForTimeout(600); await shot('8_queue');
  console.log(errors.length ? errors.join('\n') : 'Ошибок в консоли нет');
  await browser.close();
})();
