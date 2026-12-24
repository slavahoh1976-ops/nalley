// Проверка эффектов движка C++ (Windows, GitHub): каждый шейдерный эффект программы рисуется WebGL-движком программы (GLX)
// и движком C++ (Direct3D, шейдеры переведены компилятором) на одном кадре и в одно время — точки сравниваются.
const { app, BrowserWindow } = require('electron');
// WebGL программы — на том же программном Direct3D (WARP), что и движок: одна и та же математика sin() — шум совпадает
app.commandLine.appendSwitch('use-angle', 'd3d11-warp');
app.commandLine.appendSwitch('ignore-gpu-blocklist');
const path = require('path'), fs = require('fs');
const out = process.env.NFX_REPORT || path.join(__dirname, 'fx-report.json');
const rep = { fx: {} };
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: rep.err || 'время вышло', ok: false }), null, 1)); app.exit(2); }, 560000);
const W = 320, H = 180, T = 1.25, BEATS = 2.3, N = 3;
function input() {  // свой кадр: плавные градиенты, круги, полосы, мелкая сетка; альфа 255 — без потерь на умножении
  const p = new Uint8Array(W * H * 4);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const k = (y * W + x) * 4, cx = x - W * 0.6, cy = y - H * 0.45, r = Math.hypot(cx, cy);
    let R = x / W * 255, G = y / H * 255, B = 128 + 100 * Math.sin(x / 13);
    if (r < 40) { R = 250; G = 240; B = 60; } else if (r < 46) { R = 20; G = 20; B = 30; }
    if (x > 30 && x < 90 && y > 100 && y < 160) { const c = ((x >> 3) + (y >> 3)) & 1; R = G = B = c ? 230 : 15; }
    p[k] = R; p[k + 1] = G; p[k + 2] = Math.max(0, Math.min(255, B)); p[k + 3] = 255;
  }
  return p;
}
function cmp(a, b) {  // по цвету, умноженному на альфу; доля точек с отличием > 8 и > 32 уровней, наибольшее и среднее
  let n8 = 0, n32 = 0, max = 0, sum = 0; const n = a.length / 4;
  for (let i = 0; i < a.length; i += 4) { let m = 0; for (let c = 0; c < 3; c++) m = Math.max(m, Math.abs(a[i + c] * a[i + 3] / 255 - b[i + c] * b[i + 3] / 255)); m = Math.max(m, Math.abs(a[i + 3] - b[i + 3])); sum += m; max = Math.max(max, m); if (m > 8) n8++; if (m > 32) n32++; }
  return { p8: +(n8 / n * 100).toFixed(2), p32: +(n32 / n * 100).toFixed(2), max: Math.round(max), avg: +(sum / n).toFixed(2) };
}
app.whenReady().then(async () => {
  try {
    const N_ = require(path.join(__dirname, '..', 'build', 'Release', 'msout.node'));
    rep.open = N_.comp.open({ warp: true });
    rep.compile = N_.fx.compileAll();
    rep.gpu = app.getGPUFeatureStatus();
    const w = new BrowserWindow({ show: false, width: 800, height: 600, webPreferences: { contextIsolation: false, backgroundThrottling: false } });
    await w.loadFile(path.join(__dirname, '..', '..', 'web', 'index.html'));
    const js = (c) => w.webContents.executeJavaScript(c);
    await new Promise((r) => setTimeout(r, 2500));
    await js(`window.__fxT=${T};window.__fxB=${BEATS};window.__simN=1;1`);
    const keys = await js(`Object.keys(__ms.efx()).filter(k=>__ms.efx()[k].gl)`);
    rep.n = keys.length;
    const px = input(), pxs = JSON.stringify(Array.from(px));
    // диагностика: пустая цепочка должна вернуть вход; то же с одним проходом копирования
    { const e0 = N_.fx.run(px, W, H, [], T, BEATS); rep.ident = e0 && typeof e0 !== 'string' ? cmp(px, e0) : String(e0); rep.identTop = e0 && Array.from(e0.slice(0, 8)); rep.inTop = Array.from(px.slice(0, 8)); }
    const flipY = (a) => { const r = new Uint8Array(a.length); for (let y = 0; y < H; y++) r.set(a.subarray((H - 1 - y) * W * 4, (H - y) * W * 4), y * W * 4); return r; };
    for (const k of keys) {
      const g = await js(`(()=>{const r=__ms.fxTest(${JSON.stringify(k)},${pxs},${W},${H},${N});return r})()`);
      if (!g) { rep.fx[k] = { err: 'WebGL не нарисовал' }; continue; }
      let d = null; for (let i = 0; i < N; i++) d = N_.fx.run(px, W, H, g.eng, T, BEATS);
      if (!d || typeof d === 'string') { rep.fx[k] = { err: 'C++: ' + d }; continue; }
      rep.fx[k] = cmp(Uint8Array.from(g.px), d);
      if (rep.fx[k].p32 >= 1) rep.fx[k].flipped = cmp(flipY(Uint8Array.from(g.px)), d).p32;
      if (k === 'posterize' || k === 'n_fire' || k === 'kaleido') { rep.sample = rep.sample || {}; rep.sample[k] = { gl: g.px.slice(0, 16), cpp: Array.from(d.slice(0, 16)) }; }
    }
    // CSS- и canvas-эффекты: canvas программы против шейдеров движка (время 0; «Зерно» — случайное, не сравнивается)
    const C = [['bc', { b: 150, c: 60 }], ['sat', { v: 180 }], ['hue', { v: 70 }], ['gray', { v: 60 }], ['sepia', { v: 100 }], ['inv', { v: 70 }], ['blur', { v: 6 }], ['colz', {}], ['addsub', {}], ['addsub', { mode: 'sub' }],
      ['bloom', { r: 10, amt: 80 }], ['crop', { l: 10, r: 20, t: 15, b: 5 }], ['mirror', { mode: 'both' }], ['kal', {}], ['tile', { nx: 3, ny: 2 }], ['pix', { sz: 12 }], ['vig', {}], ['strobe', {}], ['rgb', { d: 9 }], ['_ch', '1011']];
    rep.css = {};
    for (const [k, pp] of C) {
      const g = await js(`__ms.engfxCanvas(${JSON.stringify(k)},${pxs},${W},${H},${JSON.stringify(pp)})`);
      const d = N_.fx.run(px, W, H, g.eng, 0, g.beats);
      rep.css[k + (typeof pp === 'string' ? pp : JSON.stringify(pp))] = d && typeof d !== 'string' ? cmp(Uint8Array.from(g.px), d) : { err: String(d) };
    }
    // полупрозрачный вход (как в движке: цвет с умножением на альфу) против WebGL (цвет без умножения)
    { const pa = Uint8Array.from(px); for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) pa[(y * W + x) * 4 + 3] = Math.round(255 * Math.min(1, Math.max(0, (x - 40) / 200)));
      const pre = Uint8Array.from(pa); for (let i = 0; i < pre.length; i += 4) for (let c = 0; c < 3; c++) pre[i + c] = Math.round(pa[i + c] * pa[i + 3] / 255);
      const pas = JSON.stringify(Array.from(pa)); rep.alpha = {};
      for (const k of ['posterize', 'exposure', 'pixblur', 'n_neon', 'chromakey']) {
        const g = await js(`__ms.fxTest(${JSON.stringify(k)},${pas},${W},${H},1)`);
        const d = N_.fx.run(pre, W, H, g.eng, T, BEATS, true);
        if (!d || typeof d === 'string') { rep.alpha[k] = { err: String(d) }; continue; }
        const gp = Uint8Array.from(g.px), gpre = Uint8Array.from(gp); for (let i = 0; i < gp.length; i += 4) for (let c = 0; c < 3; c++) gpre[i + c] = Math.round(gp[i + c] * gp[i + 3] / 255);
        let n8 = 0, mx = 0; for (let i = 0; i < d.length; i++) { const m = Math.abs(d[i] - gpre[i]); mx = Math.max(mx, m); if (m > 8) n8++; }
        rep.alpha[k] = { p8: +(n8 / d.length * 100).toFixed(2), max: mx };
      } }
    // генераторы шейдером: canvas программы против Direct3D (цвет с умножением на альфу)
    rep.gen = {};
    for (const [name, pp] of [['Цветные полосы', {}], ['Бегущая линия', {}], ['Бегущая линия', { tr: false }], ['Полосы', {}], ['Шашки', {}], ['Плазма', {}], ['Градиент', { ang: 30 }], ['Сплошной цвет', {}], ['Круги', {}], ['Точки', {}], ['Волны', {}]]) {
      const g = await js(`__ms.genCanvas(${JSON.stringify(name)},${JSON.stringify(pp)},3.217,${W},${H})`);
      const d = g && N_.fx.gen(name, g.U.P, g.U.C0, g.U.C1, 3.217, W, H);
      if (!d) { rep.gen[name + JSON.stringify(pp)] = { err: 'нет кадра' }; continue; }
      let n8 = 0, n32 = 0, mx = 0; for (let i = 0; i < d.length; i += 4) { let m = 0; for (let c = 0; c < 4; c++) { const gv = c < 3 ? Math.round(g.px[i + c] * g.px[i + 3] / 255) : g.px[i + 3]; m = Math.max(m, Math.abs(d[i + c] - gv)); } mx = Math.max(mx, m); if (m > 8) n8++; if (m > 32) n32++; }
      rep.gen[name + JSON.stringify(pp)] = { p8: +(n8 / (d.length / 4) * 100).toFixed(2), p32: +(n32 / (d.length / 4) * 100).toFixed(2), max: mx };
    }
    rep.genBad = Object.entries(rep.gen).filter(([, x]) => x.err || x.p32 >= 1).map(([k]) => k);
    // эффекты с шумом: младшие знаки sin() у SwiftShader (WebGL здесь) и WARP разные — сверяем с целочисленным шумом в обоих
    const noisy = Object.entries(rep.fx).filter(([, x]) => !x.err && x.p32 >= 1).map(([k]) => k);
    if (noisy.length) {
      N_.fx.intHash(true);
      await w.loadFile(path.join(__dirname, '..', '..', 'web', 'index.html'), { query: { inthash: '1' } });
      await new Promise((r) => setTimeout(r, 2500));
      await js(`window.__fxT=${T};window.__fxB=${BEATS};window.__simN=1;1`);
      for (const k of noisy) {
        const g = await js(`__ms.fxTest(${JSON.stringify(k)},${pxs},${W},${H},${N})`);
        let d = null; for (let i = 0; i < N; i++) d = N_.fx.run(px, W, H, g.eng, T, BEATS);
        rep.fx[k].intHash = d && typeof d !== 'string' ? cmp(Uint8Array.from(g.px), d) : { err: String(d) };
      }
      N_.fx.intHash(false);
    }
    const ok1 = (x) => x.p8 !== undefined && (x.p32 < 1 || (x.intHash && x.intHash.p32 < 3));  // шум от дробных координат: последний бит — другое случайное число
    const v = Object.values(rep.fx);
    rep.summary = { всего: v.length, совпали: v.filter((x) => x.p8 !== undefined && x.p8 < 1).length, близко: v.filter((x) => x.p8 >= 1 && x.p32 < 1).length,
      сшумом_совпали: Object.entries(rep.fx).filter(([, x]) => x.p32 >= 1 && x.intHash && x.intHash.p32 < 1).map(([k]) => k),
      расходятся: Object.entries(rep.fx).filter(([, x]) => x.err || !ok1(x)).map(([k, x]) => k + (x.err ? ' ' + x.err : ' ' + x.p32 + '%' + (x.intHash ? ' / цел.шум ' + x.intHash.p32 + '%' : ''))) };
    rep.cssBad = Object.entries(rep.css).filter(([k, x]) => x.err || x.p32 >= 1.5).map(([k]) => k);
    rep.alphaBad = Object.entries(rep.alpha || {}).filter(([, x]) => x.err || x.p8 >= 1).map(([k]) => k);
    rep.ok = rep.genBad.length === 0 && rep.alphaBad.length === 0 && rep.compile.failed === 0 && rep.summary.расходятся.length === 0 && rep.cssBad.length === 0;
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  fs.writeFileSync(out, JSON.stringify(rep, null, 1)); console.log(JSON.stringify(rep)); app.exit(0);
});
