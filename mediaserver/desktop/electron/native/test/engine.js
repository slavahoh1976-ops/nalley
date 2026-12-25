// Проверка движка C++ целиком на Windows: диск → распаковка → композиция Direct3D → окно выхода, без JS на пути кадра.
// По часам движка каждый такт должен показывать «свой» кадр; снимок кадра сверяется с эталоном по номерам показанных кадров.
const { app } = require('electron');
const path = require('path'), fs = require('fs');
const R = require('./compref.js');
const out = process.env.NENG_REPORT || path.join(__dirname, 'engine-report.json');
const rep = {};
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: 'время вышло', ok: false }), null, 2)); app.exit(2); }, 170000);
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
    // снимок слоя для слайса экрана: слой 12 ещё раз — на отдельный кадр (в композицию не идёт), превью показывает его по cap
    { const sq = (r, g, b) => { const a = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { a[i] = r; a[i + 1] = g; a[i + 2] = b; a[i + 3] = 255; } return a; };
      const L11 = { id: 11, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], inv: R.layerInv(W, H, 0, 0, 0, W / 4, H / 4), a: 1, bm: 0 };
      const L12 = { id: 12, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], inv: R.layerInv(W, H, -W / 2 + 40, -H / 2 + 40, 0, 10, 10), a: 1, bm: 0 };
      rep.capSet = N.engine.set({ w: W, h: H, dark: 0, layers: [L11, L12, { op: 'cb' }, { op: 'd', id: 12 }, { op: 'ce', cap: 0 }] });
      N.engine.pix(11, 4, 4, sq(255, 0, 0)); N.engine.pix(12, 4, 4, sq(0, 0, 255));
      const grab = async (cap) => { const o = { w: 200, h: 120, every: 1, since: 0 }; if (cap != null) o.cap = cap; N.engine.preview(o); await sleep(500); N.engine.preview(o); await sleep(300); const r = N.engine.preview(o); if (!r || !r.px) return null;
        const at = (x, y) => { const i = (y * r.w + x) * 4; return [r.px[i], r.px[i + 1], r.px[i + 2], r.px[i + 3]]; }; return { центр: at(100, 60), угол: at(20, 20) }; };
      await sleep(600);
      rep.cap = { снимок: await grab(0), композиция: await grab(null) };
      N.engine.preview(0); }
    // наплыв по часам движка: одна команда — дальше прозрачность ведёт движок сам (программа больше ничего не шлёт)
    { const sq = (r, g, b) => { const a = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { a[i] = r; a[i + 1] = g; a[i + 2] = b; a[i + 3] = 255; } return a; };
      const full = (id, fade) => ({ id, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], inv: R.layerInv(W, H, 0, 0, 0, W / 4, H / 4), a: 1, bm: 0, fade });
      const t0 = Date.now(), jsT = 1000000;  // часы программы условные: начало наплыва = jsT
      N.engine.set({ w: W, h: H, dark: 0, jsT, layers: [full(21, [-1, jsT, 2000]), full(22, [1, jsT, 2000])] });
      N.engine.pix(21, 4, 4, sq(255, 0, 0)); N.engine.pix(22, 4, 4, sq(0, 0, 255));
      const center = async (ms) => { await sleep(Math.max(0, ms - (Date.now() - t0))); const o = { w: 200, h: 120, every: 1, since: 0 }; N.engine.preview(o); await sleep(80); N.engine.preview(o); await sleep(60); const r = N.engine.preview(o); if (!r || !r.px) return null; const i = (60 * r.w + 100) * 4; return [r.px[i], r.px[i + 1], r.px[i + 2], Date.now() - t0]; };
      rep.fade = { в_1с: await center(1000), в_2_5с: await center(2600) }; N.engine.preview(0); }
    // анимация положения по часам движка (⚙ таймлайн): квадрат едет по X от −100 до +100 за 2 с — одна команда, матрицу строит движок
    { const sq = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { sq[i] = 255; sq[i + 3] = 255; }
      const t0 = Date.now(), jsT = 5000000;
      N.engine.set({ w: W, h: H, dark: 0, jsT, layers: [{ id: 31, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], a: 1, bm: 0,
        tf: [null, [0, 0, 0, 0, 0, 1, 1, 1, 0, 0], [0, 0, 0, 0, 0, 10, 1, 1, 0, 0]], an: [[2, 0, 1, -100, 100, 0, 1, jsT, 2, 4]] }] });
      N.engine.pix(31, 4, 4, sq);
      const xAt = async (ms) => { await sleep(Math.max(0, ms - (Date.now() - t0))); const o = { w: 200, h: 120, every: 1, since: 0 }; N.engine.preview(o); await sleep(60); N.engine.preview(o); await sleep(50); const r = N.engine.preview(o); if (!r || !r.px) return null;
        let sx = 0, n = 0; for (let x = 0; x < r.w; x++) { const i = (60 * r.w + x) * 4; if (r.px[i] > 128) { sx += x; n++; } } return n ? [+(sx / n).toFixed(1), n, Date.now() - t0] : [-1, 0, Date.now() - t0]; };
      rep.anim = { в_0_5с: await xAt(500), в_1_5с: await xAt(1500), в_2_5с: await xAt(2500) }; N.engine.preview(0); }
    // анимация параметра эффекта по таблице (инверсия 0→100 за 2 с), таймкод и огибающая — всё по часам движка
    { const sq = (r, g, b) => { const a = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { a[i] = r; a[i + 1] = g; a[i + 2] = b; a[i + 3] = 255; } return a; };
      const full = { id: 51, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], inv: R.layerInv(W, H, 0, 0, 0, W / 4, H / 4), a: 1, bm: 0 };
      const tab = []; for (let i = 0; i <= 16; i++) tab.push(100 * i / 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
      const jsT = 9000000, t0 = Date.now();
      N.engine.set({ w: W, h: H, dark: 0, jsT, layers: [Object.assign({}, full, { fx: [{ k: '=inv', id: 'ta', P: [0, 0, 0, 0, 0, 0, 0, 0], C0: [0, 0, 0, 0], C1: [0, 0, 0, 0], KC: 1, st: '', on: false, n: 1, an: [-1, 0, 1, 0, 1, 0, 1, jsT, 2, 4, 0, 0], tab }] })] });
      N.engine.pix(51, 4, 4, sq(255, 0, 0));
      const px = async (ms, x, y) => { await sleep(Math.max(0, ms - (Date.now() - t0))); const o = { w: 200, h: 120, every: 1, since: 0 }; N.engine.preview(o); await sleep(60); N.engine.preview(o); await sleep(50); const r = N.engine.preview(o); if (!r || !r.px) return null; const i = ((y || 60) * r.w + (x || 100)) * 4; return [r.px[i], r.px[i + 1], r.px[i + 2]]; };
      rep.fxAnim = { в_1с: await px(1000), в_2_5с: await px(2500) };
      // таймкод: квадрат по X от −100 до +100 за 2 с начиная с ТС 100 с; программа говорит «сейчас ТС 99,5 и идёт»
      const sqR = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { sqR[i] = 255; sqR[i + 3] = 255; }
      const xOf = async (ms, base) => { await sleep(Math.max(0, ms - (Date.now() - base))); const o = { w: 200, h: 120, every: 1, since: 0 }; N.engine.preview(o); await sleep(60); N.engine.preview(o); await sleep(50); const r = N.engine.preview(o); if (!r || !r.px) return -1; let sx = 0, n = 0; for (let x = 0; x < r.w; x++) { if (r.px[(60 * r.w + x) * 4] > 128) { sx += x; n++; } } return n ? +(sx / n).toFixed(1) : -1; };
      const sqL = (an) => ({ id: 52, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], a: 1, bm: 0, tf: [null, [0, 0, 0, 0, 0, 1, 1, 1, 0, 0], [0, 0, 0, 0, 0, 10, 1, 1, 0, 0]], an: [an] });
      const j2 = 12000000, b2 = Date.now();
      N.engine.set({ w: W, h: H, dark: 0, jsT: j2, tc: [99.5, j2, 1], layers: [sqL([2, 0, 5, -100, 100, 0, 1, 100, 2, 4, 0, 0])] }); N.engine.pix(52, 4, 4, sqR);
      rep.tcAnim = { в_1_5с: await xOf(1500, b2) };  // ТС = 101 → середина пути → x ≈ 100
      const j3 = 15000000, b3 = Date.now();
      N.engine.set({ w: W, h: H, dark: 0, jsT: j3, layers: [sqL([2, 0, 6, -100, 100, 0, 0, j3, 2, 4, [0, 0, 0.5, 1, 1, 0], 1])] }); N.engine.pix(52, 4, 4, sqR);
      rep.envAnim = { в_1с: await xOf(1000, b3) };  // огибающая на вершине → x = 150
      const f1 = rep.fxAnim.в_1с, f2 = rep.fxAnim.в_2_5с;
      rep.anim2Ok = !!(f1 && f2 && Math.abs(f1[0] - 128) < 30 && Math.abs(f1[1] - 128) < 30 && f2[0] < 15 && f2[1] > 240 && f2[2] > 240 && Math.abs(rep.tcAnim.в_1_5с - 100) < 8 && Math.abs(rep.envAnim.в_1с - 150) < 8); }
    // маршрутизатор: снимок слоя 61 перед ним (в том же кадре), сам — сдвинут на 100 px; и генератор «Шум»
    { const sqR = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { sqR[i] = 255; sqR[i + 3] = 255; }
      const L61 = { id: 61, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], inv: R.layerInv(W, H, -W / 2 + 40, -H / 2 + 40, 0, 10, 10), a: 1, bm: 0 };
      const L62 = { id: 62, kind: 5, cap: 32, sw: W, sh: H, q: [-W / 2, -H / 2, W, H], inv: R.layerInv(W, H, 100, 0, 0, 1, 1), a: 1, bm: 0 };
      N.engine.set({ w: W, h: H, dark: 0, layers: [{ op: 'cb' }, { op: 'd', id: 61 }, { op: 'ce', cap: 32 }, L61, L62] }); N.engine.pix(61, 4, 4, sqR);
      await sleep(500); const o = { w: 200, h: 120, every: 1, since: 0 }; N.engine.preview(o); await sleep(200); N.engine.preview(o); await sleep(100); const r = N.engine.preview(o);
      const at = (x, y) => { const i = (y * r.w + x) * 4; return [r.px[i], r.px[i + 1], r.px[i + 2]]; };
      rep.router = r && r.px ? { свой: at(20, 20), через_маршрутизатор: at(70, 20), между: at(45, 20) } : null;
      N.engine.set({ w: W, h: H, dark: 0, layers: [{ id: 63, kind: 2, gen: 'Шум', gP: [4, 0, 0, 0, 0, 0, 0, 0], gC0: [0, 0, 0, 0], gC1: [0, 0, 0, 0], sw: W, sh: H, q: [-W / 2, -H / 2, W, H], inv: R.layerInv(W, H, 0, 0, 0, 1, 1), a: 1, bm: 0 }] });
      await sleep(400); N.engine.preview(o); await sleep(150); N.engine.preview(o); await sleep(100); const r2 = N.engine.preview(o);
      if (r2 && r2.px) { const v = new Set(); for (let x = 0; x < 200; x += 7) v.add(r2.px[(60 * r2.w + x) * 4]); rep.noise = { разных_значений: v.size }; } else rep.noise = null;
      const rr = rep.router; rep.routerOk = !!(rr && rr.свой[0] > 200 && rr.через_маршрутизатор[0] > 200 && rr.между[0] < 40 && rep.noise && rep.noise.разных_значений > 10); }
    // экран из экрана + второй канал превью (монитор экрана/слоя)
    { const sq = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { sq[i] = 255; sq[i + 3] = 255; }
      const full = { id: 81, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], inv: R.layerInv(W, H, 0, 0, 0, W / 4, H / 4), a: 1, bm: 0 };
      const sl = (src) => ({ src, in: [W / 2, H / 2, W, H, 0], out: [W / 2, H / 2, W, H, 0], pts: null, flip: 0, soft: null, bbg: false, br: 0, ct: 0, rgb: [0, 0, 0], fast: true });
      const scr = (src) => ({ keys: [], w: W, h: H, on: true, op: 1, slices: [sl(src)], masks: [] });
      N.engine.set({ w: W, h: H, dark: 0, layers: [full], screens: [scr(-1), scr(-10)] }); N.engine.pix(81, 4, 4, sq);
      await sleep(500); const o = { slot: 1, w: 100, h: 60, cap: -11, since: 0 }; N.engine.preview(o); await sleep(200); N.engine.preview(o); await sleep(100); const r = N.engine.preview(o);
      rep.scrScr = r && r.px ? { центр: [r.px[(30 * r.w + 50) * 4], r.px[(30 * r.w + 50) * 4 + 1], r.px[(30 * r.w + 50) * 4 + 2]], w: r.w } : null;
      N.engine.preview({ slot: 1, w: 0, h: 0 });
      rep.scrScrOk = !!(rep.scrScr && rep.scrScr.центр[0] > 200 && rep.scrScr.центр[1] < 40 && rep.scrScr.w === 100); }
    // декодер LTC движка: тест кодирует 2 с LTC (25 к/с) с 01:02:03:04 — движок должен прочитать кадры подряд
    { const sr = 48000, fps = 25, spb = sr / (fps * 80), sig = []; let lvl = 0.5;
      const SY = [0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1];
      for (let k = 0; k < 50; k++) { let fr = 4 + k, sc = 3, mi = 2, hr = 1; sc += Math.floor(fr / fps); fr %= fps;
        const b = new Array(80).fill(0), put = (i, v, n) => { for (let j = 0; j < n; j++) b[i + j] = (v >> j) & 1; };
        put(0, fr % 10, 4); put(8, Math.floor(fr / 10), 2); put(16, sc % 10, 4); put(24, Math.floor(sc / 10), 3); put(32, mi % 10, 4); put(40, Math.floor(mi / 10), 3); put(48, hr % 10, 4); put(56, Math.floor(hr / 10), 2);
        for (let i = 0; i < 16; i++) b[64 + i] = SY[i];
        for (let i = 0; i < 80; i++) { lvl = -lvl; const n = Math.round(spb * (k * 80 + i + 1)) - Math.round(spb * (k * 80 + i)); for (let j = 0; j < n; j++) { if (b[i] && j === Math.floor(n / 2)) lvl = -lvl; sig.push(lvl); } } }
      const fr = N.engine.ltcTest(new Float32Array(sig), sr);
      rep.ltc = { кадров: fr.length, первый: fr[0], шаг: fr.length > 2 ? +(fr[2][0] - fr[1][0]).toFixed(4) : 0 };
      rep.ltcOk = fr.length > 40 && fr[0][1] === 25 && Math.abs(fr[1][0] - fr[0][0] - 0.04) < 1e-6 && fr[0][0] > 3723 && fr[0][0] < 3725; }
    // NDI по кругу: движок шлёт красную композицию как «ms-test» и сам же её принимает (вид 7)
    { const sq = new Uint8Array(64); for (let i = 0; i < 64; i += 4) { sq[i] = 255; sq[i + 3] = 255; }
      const full = { id: 91, kind: 3, sw: 4, sh: 4, q: [-2, -2, 4, 4], inv: R.layerInv(W, H, 0, 0, 0, W / 4, H / 4), a: 1, bm: 0 };
      N.engine.set({ w: W, h: H, dark: 0, layers: [full] }); N.engine.pix(91, 4, 4, sq);
      const o1 = N.engine.ndiOut({ on: true, name: 'ms-test' }); rep.ndi = { выход: { ok: o1.ok, err: o1.err } };
      let src = null; for (let k = 0; k < 10 && !src; k++) { const l = N.engine.ndiSources(1000); rep.ndi.библиотека = l.ok ? 'есть' : l.err; src = (l.list || []).find((x) => /ms-test/.test(x)); }
      rep.ndi.источник = src || null;
      if (src) {
        N.engine.set({ w: W, h: H, dark: 0, layers: [{ id: 92, kind: 7, path: src, sw: W, sh: H, q: [-W / 2, -H / 2, W, H], inv: R.layerInv(W, H, 0, 0, 0, 1, 1), a: 1, bm: 0 }] });
        await sleep(3000); const st = N.engine.stats(0.4), l = st.layers && st.layers.find((x) => x.id === 92), os = N.engine.ndiOut({});
        const o = { w: 100, h: 60, every: 1, since: 0 }; N.engine.preview(o); await sleep(150); N.engine.preview(o); await sleep(100); const r = N.engine.preview(o);
        rep.ndi.приём = { состояние: l && l.ndiState, тип: l && l.ndiType, адрес: l && l.ndiUrl, кадров: l && l.ndiFrames, размер: l && [l.ndiW, l.ndiH], err: l && l.err, центр: r && r.px ? [r.px[(30 * r.w + 50) * 4], r.px[(30 * r.w + 50) * 4 + 1], r.px[(30 * r.w + 50) * 4 + 2]] : null };
        rep.ndi.отправлено = os.frames; rep.ndi.подключений = os.conn;
      }
      N.engine.ndiOut({ on: false });
      const P2 = rep.ndi.приём; rep.ndiOk = !!(P2 && P2.кадров > 20 && P2.центр && P2.центр[0] > 100 && P2.центр[0] > 3 * P2.центр[1] + 20 && P2.размер && P2.размер[0] === W); }
    // звук движка: WAV-рампа (значение = позиция в клипе) — микшер играет по часам слоя; проверка без звуковой карты (audioMix)
    { const sr = 48000, dur = 1.2, nS = Math.round(sr * dur), buf = Buffer.alloc(44 + nS * 2);
      buf.write('RIFF', 0); buf.writeUInt32LE(36 + nS * 2, 4); buf.write('WAVE', 8); buf.write('fmt ', 12); buf.writeUInt32LE(16, 16); buf.writeUInt16LE(1, 20); buf.writeUInt16LE(1, 22);
      buf.writeUInt32LE(sr, 24); buf.writeUInt32LE(sr * 2, 28); buf.writeUInt16LE(2, 32); buf.writeUInt16LE(16, 34); buf.write('data', 36); buf.writeUInt32LE(nS * 2, 40);
      for (let i = 0; i < nS; i++) buf.writeInt16LE(Math.round(0.9 * (i / sr) / dur * 32767), 44 + i * 2);
      const wav = path.join(require('os').tmpdir(), 'ms-eng-ramp.wav'); fs.writeFileSync(wav, buf);
      const LA = (extra) => [Object.assign({ id: 41, path: P.q, rate: 1, loop: 0, inv: R.layerInv(W, H, 0, 0, 0, W / 320, H / 180), q: [-160, -90, 320, 180], a: 1, bm: 0, au: [wav, 1] }, extra)];
      N.engine.set({ w: W, h: H, dark: 0, layers: LA({ pos: 0.1 }) }); await sleep(1500);
      const q = (t) => { N.engine.audioMix(t, 64); const m = N.engine.audioMix(t, 64); return m[0] / 0.9 * dur; };
      const step = (dt) => { const t = N.engine.now(), a = q(t), b = q(t + dt); return +((((b - a) % dur) + dur) % dur).toFixed(4); };
      rep.audio = { сдвиг_0_25с: step(0.25) };
      N.engine.set({ layers: LA({ rate: 2 }) }); await sleep(100); rep.audio.сдвиг_0_25с_x2 = step(0.25);
      N.engine.set({ layers: LA({ play: false }) }); await sleep(100); { const t = N.engine.now(); N.engine.audioMix(t, 64); const m = N.engine.audioMix(t, 64); rep.audio.пауза = +Math.abs(m[0]).toFixed(4); }
      N.engine.set({ layers: LA({ play: true, rate: 1, au: [wav, 0.5] }) }); await sleep(100);
      { const t = N.engine.now(); N.engine.audioMix(t, 4800); let mx = 0; for (let k = 0; k < 3; k++) { const m = N.engine.audioMix(t + k * 0.4, 24000); for (let i = 0; i < m.length; i += 2) mx = Math.max(mx, m[i]); } rep.audio.пик_при_0_5 = +mx.toFixed(3); }
      try { rep.audio.устройства = (N.engine.audioDevices() || []).length; const a = N.engine.audio({ on: true }); rep.audio.вывод = { ok: a.ok, err: a.err, dev: a.dev, rate: a.rate }; await sleep(300); N.engine.audio({ on: false }); } catch (e) { rep.audio.вывод = String(e); }
      const A = rep.audio; rep.audioOk = Math.abs(A.сдвиг_0_25с - 0.25) < 0.01 && Math.abs(A.сдвиг_0_25с_x2 - 0.5) < 0.01 && A.пауза < 0.001 && A.пик_при_0_5 > 0.4 && A.пик_при_0_5 < 0.46; }
    // 1080p на этом устройстве (на GitHub — программный Direct3D, на видеокарте в разы быстрее)
    N.engine.set({ w: 1920, h: 1080, layers: layers().map((l) => Object.assign(l, { inv: R.layerInv(1920, 1080, 0, 0, l.id * 7, 4, 4) })) });
    await sleep(2000);
    const s3 = N.engine.stats(0.4); rep.hd = { отрисовка_мс: +s3.renderMs.toFixed(2), не_успел: s3.overrun };
    N.engine.stop(); N.close('e');
    const lay = [...rep.run1.слои, ...rep.run2.слои];
    const cs = rep.cap && rep.cap.снимок, cc = rep.cap && rep.cap.композиция;
    rep.capOk = !!(cs && cc && cs.центр[0] < 30 && cs.угол[2] > 200 && cs.угол[0] < 60 && cc.центр[0] > 200 && cc.угол[2] > 200);
    const f1 = rep.fade && rep.fade.в_1с, f2 = rep.fade && rep.fade.в_2_5с;
    rep.fadeOk = !!(f1 && f2 && f1[0] > 50 && f1[0] < 210 && f1[2] > 50 && f1[2] < 210 && f2[0] < 20 && f2[2] > 235);
    const ax = (k, want, tol) => { const v = rep.anim && rep.anim[k]; if (!v || v[0] < 0) return false; const tt = v[2] / 1000; const exp = 100 + Math.max(-100, Math.min(100, -100 + 100 * tt)) / 2; return Math.abs(v[0] - exp) < tol; };
    rep.animOk = !!(ax('в_0_5с', 0, 6) && ax('в_1_5с', 0, 6) && rep.anim.в_2_5с && Math.abs(rep.anim.в_2_5с[0] - 150) < 3);
    rep.ok = !!(rep.ndiOk && rep.ltcOk && rep.scrScrOk && rep.routerOk && rep.anim2Ok && rep.audioOk && rep.animOk && rep.fadeOk && rep.capOk && rep.start.ok && lay.length === 6 && lay.every((l) => l.не_тот_кадр <= 2 && !l.err) && rep.snapshot.bad === 0 && rep.out && rep.out.frames > 0 && rep.out.presents > 0);
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.exit(0);
});
