// Проверка движка вывода на Windows (GitHub): самотест модуля и настоящий путь «закадровое окно → общая текстура → окно движка».
const { app, BrowserWindow } = require("electron");
const path = require("path"), fs = require("fs");
const out = process.env.NOUT_REPORT || path.join(__dirname, "report.json");
const rep = { electron: process.versions.electron };
let N;
try { N = require(path.join(__dirname, "..", "build", "Release", "msout.node")); rep.loaded = true; } catch (e) { rep.loaded = false; rep.err = String(e); }
app.whenReady().then(async () => {
  if (N) {
    try { rep.selftest = N.selftest(); } catch (e) { rep.selftestErr = String(e); }
    const win = new BrowserWindow({ width: 640, height: 360, show: false, webPreferences: { offscreen: { useSharedTexture: true }, offscreenUseSharedTexture: true } });
    const st = { paints: 0, tex: 0, handle: 0, ok: 0, fmt: "", keys: "" };
    N.open("t", 0, 0, 320, 180);
    win.webContents.setFrameRate(60);
    win.webContents.on("paint", (e, dirty, img, tex) => {
      st.paints++; const T = tex || (e && e.texture); if (!T) return; st.tex++;
      try { const ti = T.textureInfo || {}; st.keys = Object.keys(ti).join(","); st.fmt = ti.pixelFormat || ""; const hb = ti.sharedTextureHandle || (ti.handle && (ti.handle.ntHandle || ti.handle.sharedTextureHandle)); if (hb) { st.handle++; if (N.present("t", hb)) st.ok++; } } catch (er) { st.err = String(er); } finally { try { T.release(); } catch (er) {} }
    });
    win.loadURL("data:text/html,<body style='margin:0;background:#000'><canvas id=c width=640 height=360></canvas><script>const g=c.getContext('2d');let t=0;(function f(){t++;g.fillStyle='hsl('+t%360+',80%,50%)';g.fillRect(0,0,640,360);requestAnimationFrame(f)})()</script>");
    await new Promise((r) => setTimeout(r, 4000));
    rep.osr = st; try { rep.stats = N.stats("t"); rep.info = N.info(); } catch (e) { rep.statsErr = String(e); }
    try { N.close("t"); } catch (e) {}
  }
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.quit();
});
