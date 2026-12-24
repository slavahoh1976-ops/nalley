// Проверка экранов движка C++ (Windows): renderScreen программы против Direct3D на одном кадре композиции
const { app, BrowserWindow } = require('electron');
const path = require('path'), fs = require('fs');
const out = process.env.NSCR_REPORT || path.join(__dirname, 'scr-report.json');
const rep = { sc: {} };
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: rep.err || 'время вышло', ok: false }), null, 1)); app.exit(2); }, 170000);
const W = 320, H = 180;
app.whenReady().then(async () => {
  try {
    const N = require(path.join(__dirname, '..', 'build', 'Release', 'msout.node'));
    rep.open = N.comp.open({ warp: true });
    const w = new BrowserWindow({ show: false, width: 800, height: 600, webPreferences: { contextIsolation: false, backgroundThrottling: false } });
    await w.loadFile(path.join(__dirname, '..', '..', 'web', 'index.html'));
    const js = (c) => w.webContents.executeJavaScript(c);
    await new Promise((r) => setTimeout(r, 2500));
    const px = []; for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) px.push(Math.round(x * 0.8), Math.round(y * 1.4), ((x >> 4) + (y >> 4)) & 1 ? 220 : 30, 255);
    const comp = Uint8Array.from(px), pxs = JSON.stringify(px);
    for (const [name, sc] of require('./scrscen.js')) {
      const g = await js(`__ms.scrTest(${JSON.stringify(JSON.stringify(sc))},${pxs},${W},${H})`);
      const d = N.scr.render(comp, W, H, g.desc);
      if (!d || typeof d === 'string') { rep.sc[name] = { err: String(d) }; continue; }
      let n8 = 0, n32 = 0, mx = 0; const n = d.length / 4;
      for (let i = 0; i < d.length; i += 4) { let m = 0; for (let c = 0; c < 4; c++) { const gv = c < 3 ? g.px[i + c] * g.px[i + 3] / 255 : g.px[i + 3]; m = Math.max(m, Math.abs(d[i + c] - gv)); } mx = Math.max(mx, Math.round(m)); if (m > 8) n8++; if (m > 32) n32++; }
      rep.sc[name] = { p8: +(n8 / n * 100).toFixed(2), p32: +(n32 / n * 100).toFixed(2), max: mx };
    }
    rep.ok = Object.values(rep.sc).every((x) => !x.err && x.p32 < 1);
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  fs.writeFileSync(out, JSON.stringify(rep, null, 1)); console.log(JSON.stringify(rep)); app.exit(0);
});
