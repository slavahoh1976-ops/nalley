// Проверка движка C++ целиком на Windows: диск → распаковка → композиция Direct3D → окно выхода, без JS на пути кадра.
// По часам движка каждый такт должен показывать «свой» кадр; снимок кадра сверяется с эталоном по номерам показанных кадров.
const { app } = require('electron');
const path = require('path'), fs = require('fs');
const R = require('./compref.js');
const out = process.env.NENG_REPORT || path.join(__dirname, 'engine-report.json');
const rep = {};
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: 'время вышло', ok: false }), null, 2)); app.exit(2); }, 100000);
app.whenReady().then(async () => {
  try {
    const N = require(path.join(__dirname, '..', 'build', 'Release', 'msout.node'));
    const D = require(path.join(__dirname, '..', 'build', 'Release', 'msdec.node'));
    const { movIndex } = require(path.join(__dirname, '..', '..', 'vlp', 'engine', 'dxvpost.js'));
    const DATA = path.join(__dirname, 'data'), W = 400, H = 240;
    const P = { q: path.join(DATA, 'thq.mov'), a: path.join(DATA, 'thA.mov'), d: path.join(DATA, 'th1.mov') };
    const layers = (extra) => [
      Object.assign({ id: 1, path: P.q, rate: 1, loop: 0, inv: R.layerInv(W, H, 0, 0, 0, W / 320, H / 180), q: [-160, -90, 320, 180], a: 1, bm: 0 }, extra && extra[1]),
      Object.assign({ id: 2, path: P.a, rate: 2, loop: 2, inv: R.layerInv(W, H, 30, -12, 12, 0.8, 0.8), q: [-160, -90, 320, 180], a: 0.7, bm: 2 }, extra && extra[2]),
      Object.assign({ id: 3, path: P.d, rate: -1.5, loop: 0, inv: R.layerInv(W, H, -60, 40, -25, 0.6, 0.5), q: [-160, -90, 320, 180], a: 0.5, bm: 5 }, extra && extra[3])];
    rep.start = N.engine.start({ w: W, h: H, fps: 30, warp: true });
    N.open('e', 0, 0, W, H);
    rep.set1 = N.engine.set({ w: W, h: H, dark: 0.25, layers: layers({ 1: { pos: 0 }, 2: { pos: 0 }, 3: { pos: 1 } }) });
    await sleep(3000);
    const brief = (s) => ({ такты: s.ticks, не_успел: s.overrun, отрисовка_мс: +s.renderMs.toFixed(2), слои: s.layers.map((l) => ({ id: l.id, не_тот_кадр: l.wrong, из: l.ticks, распаковка_мс: +l.decMs.toFixed(2), err: l.err })) });
    rep.run1 = brief(N.engine.stats(0.4));
    // снимок кадра → эталон по показанным кадрам
    const sn = N.engine.snapshot();
    if (sn) {
      const fr = (file, i) => { const ix = movIndex(file), fd = fs.openSync(file, 'r'), b = Buffer.alloc(ix.sizes[i]); fs.readSync(fd, b, 0, b.length, ix.offs[i]); fs.closeSync(fd); return R.decodeLayer(D.decodePacket(ix.fourcc, new Uint8Array(b), ix.w, ix.h), ix.w, ix.h); };
      const L = layers(), BM = ['source-over', 'multiply', 'screen', 'overlay', 'difference', 'lighter'];
      const img = R.composite(W, H, L.filter((l) => sn.shown[l.id] != null).map((l) => ({ img: fr(l.path, sn.shown[l.id]), inv: l.inv, q: l.q, a: l.a, bm: BM[l.bm] })), 0.25);
      rep.snapshot = Object.assign(R.diff(sn.px, img, 3), { кадры: sn.shown });
    } else rep.snapshot = { err: 'нет снимка' };
    // на ходу: скорость и направление, перемотка третьего слоя
    rep.set2 = N.engine.set({ layers: layers({ 1: { rate: 0.6 }, 2: { rate: -1 }, 3: { rate: 1, pos: 0.2 } }) });
    await sleep(2000);
    rep.run2 = brief(N.engine.stats(0.4));
    rep.out = N.stats('e');
    // 1080p на этом устройстве (на GitHub — программный Direct3D, на видеокарте в разы быстрее)
    N.engine.set({ w: 1920, h: 1080, layers: layers().map((l) => Object.assign(l, { inv: R.layerInv(1920, 1080, 0, 0, l.id * 7, 4, 4) })) });
    await sleep(2000);
    const s3 = N.engine.stats(0.4); rep.hd = { отрисовка_мс: +s3.renderMs.toFixed(2), не_успел: s3.overrun };
    N.engine.stop(); N.close('e');
    const lay = [...rep.run1.слои, ...rep.run2.слои];
    rep.ok = !!(rep.start.ok && lay.length === 6 && lay.every((l) => l.не_тот_кадр <= 2 && !l.err) && rep.snapshot.bad === 0 && rep.out && rep.out.frames > 0 && rep.out.presents > 0);
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.exit(0);
});
