// Проверка композитора Direct3D (Windows, GitHub): кадры всех видов и сцены из нескольких слоёв сверяются с эталоном
// (compref.js — он сам сверен с WebGL программы). Допуск — 3 уровня из 255 (разное округление распаковки BC).
const { app } = require('electron');
const path = require('path'), fs = require('fs');
const R = require('./compref.js'), S = require('./compscen.js');
const out = process.env.NCOMP_REPORT || path.join(__dirname, 'comp-report.json');
const rep = {};
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: 'время вышло', ok: false }), null, 2)); app.exit(2); }, 150000);
app.whenReady().then(() => {
  try {
    const N = require(path.join(__dirname, '..', 'build', 'Release', 'msout.node'));
    const D = require(path.join(__dirname, '..', 'build', 'Release', 'msdec.node'));
    const { movIndex } = require(path.join(__dirname, '..', '..', 'vlp', 'engine', 'dxvpost.js'));
    rep.open = N.comp.open({ warp: true });
    const F = S.frames(D, movIndex), ids = {}, ref = {};
    rep.dec = {};
    Object.keys(F).forEach((k, i) => {
      ids[k] = i + 1; ref[k] = R.decodeLayer(F[k].t, F[k].vw, F[k].vh);
      const ok = N.comp.frame(ids[k], F[k].t, F[k].vw, F[k].vh), px = N.comp.layerPixels(ids[k]);
      rep.dec[k] = ok && px ? R.diff(px, ref[k].px, 3) : { err: 'нет кадра' };
    });
    rep.sc = {};
    for (const s of S.scenes()) {
      N.comp.begin(s.W, s.H);
      for (const l of s.layers) {
        if (l.op === 'gb') N.comp.groupBegin(); else if (l.op === 'ge') N.comp.groupEnd(l.a, R.BMS[l.bm]); else if (l.op === 'mb') N.comp.maskBegin(); else if (l.op === 'me') N.comp.maskEnd(l.m);
        else N.comp.layer(ids[l.f], l.inv, l.q, l.a, R.BMS[l.bm]);
      }
      const px = N.comp.end(s.dark, true), img = R.composite(s.W, s.H, s.layers.map((l) => l.op ? l : Object.assign({}, l, { img: ref[l.f] })), s.dark);
      let lit = 0; for (let i = 0; i < img.length; i += 4) lit += img[i] + img[i + 1] + img[i + 2];
      rep.sc[s.name] = px ? Object.assign(R.diff(px, img, 3), { яркость: Math.round(lit / (img.length / 4) / 3) }) : { err: 'нет кадра' };
    }
    // скорость на этом устройстве: 1920×1080, 3 слоя
    const t0 = Date.now(); let n = 0;
    while (Date.now() - t0 < 1500) { N.comp.begin(1920, 1080); N.comp.layer(ids.ycocg, R.layerInv(1920, 1080, 0, 0, 0, 6, 6), [-160, -90, 320, 180], 1, 0); N.comp.layer(ids.dxt5, R.layerInv(1920, 1080, 100, 0, 10, 4, 4), [-160, -90, 320, 180], 0.7, 2); N.comp.layer(ids.yg10, R.layerInv(1920, 1080, 0, 0, 0, 5, 5), [-128, -72, 256, 144], 0.5, 5); N.comp.end(0, n % 30 === 0); n++; }
    rep.speed = { устройство: rep.open.adapter, 'мс на кадр 1080p, 3 слоя': +((Date.now() - t0) / n).toFixed(2) };
    N.comp.close();
    const all = [...Object.values(rep.dec), ...Object.values(rep.sc)];
    rep.ok = !!rep.open.ok && all.length === 17 && all.every((x) => x.bad === 0);
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.quit();
});
