// Медиасервер — настольная версия (Windows), оболочка Electron.
// Внутри — та же программа, что в браузере (web/index.html). Оболочка добавляет:
//   • живой список дисплеев и окна видеовыхода без рамки ровно по выбранному дисплею (по одному на каждый дисплей);
//   • доступ к MIDI, микрофону и файлам без лишних вопросов;
//   • автообновление с GitHub (установщик и версия без установки), файл сверяется по SHA-256.
"use strict";
const { app, BrowserWindow, Menu, screen, session, shell, ipcMain, net, globalShortcut } = require("electron");
const path = require("path");

const APP_TITLE = "Медиасервер";
const INDEX = path.join(__dirname, "web", "index.html");
const PRELOAD = path.join(__dirname, "preload.js");
const ICON = path.join(__dirname, "build", "icon.png");
const MAC = process.platform === "darwin";
// DXV 3 / DXV HQ / HAP: сервер кадров и распаковщик из VLP (папка vlp/ — копия src/ffserve.js, src/engine/dxvpost.js, src/renderer/ffplayer.js, texdec*.js)
const { createFrameServer } = require("./vlp/ffserve");
// ffmpeg — лёгкая сборка VLP (папка ffmpeg/ рядом с программой): перекодировка в HAP в медиа-менеджере
const { createTranscoder, ffmpegPath } = require("./transcode");
// свой движок вывода (C++/Direct3D 11): окна выхода на дисплеях с vsync; кадры — общей текстурой видеокарты
let NOUT = null, NOUT_ERR = "";
try { if (process.platform === "win32") NOUT = require(path.join(__dirname, "native", "build", "Release", "msout.node").replace("app.asar" + path.sep, "app.asar.unpacked" + path.sep)); }
catch (e) { NOUT = null; NOUT_ERR = String(e && e.message || e); }
let OUT_ENGINE = "web", OUT_FAIL = "";          // "native" — вывод через движок; OUT_FAIL — почему вернулись к окнам программы
const NOUTS = new Map();                         // id дисплея → { key, got, nt, t0 }
const useNative = () => OUT_ENGINE === "native" && !!NOUT && !OUT_FAIL;
// Движок воспроизведения C++ ведёт выходы сам (кадры окон программы на экраны не идут); программа присылает ему слои
let ENG_ON = false, ENG_RUN = false;  // ENG_RUN — движок запущен (выход не откатываем к окнам, даже если кадров окна ещё нет)
process.on("uncaughtException", (e) => console.error("ошибка:", e && e.message || e));
let FFS = null;
// движок C++ — на той же видеокарте, что и программа (ноутбук с двумя видеокартами: иначе её кадры не открыть)
app.whenReady().then(() => app.getGPUInfo("basic")).then((g) => {
  const d = (g && g.gpuDevice || []).find((x) => x.active) || (g && g.gpuDevice || [])[0];
  if (d && NOUT && NOUT.prefer) NOUT.prefer(d.vendorId >>> 0, d.deviceId >>> 0);
  GPU_ACTIVE = d ? { vendorId: d.vendorId, deviceId: d.deviceId } : null;
}).catch(() => {});
let GPU_ACTIVE = null;
const ffReady = app.whenReady().then(() => createFrameServer(() => ffmpegPath(app) || "ffmpeg-нет-в-медиасервере")).then((s) => (FFS = s)).catch((e) => { console.error("сервер кадров:", e); FFS = null; });
function dxvKind(file) {
  const fs = require("fs"); let fd;
  try {
    fd = fs.openSync(file, "r"); const buf = Buffer.alloc(1 << 20);
    for (let pos = 0, i = 0; i < 24; i++, pos += buf.length - 8) {
      const n = fs.readSync(fd, buf, 0, buf.length, pos); if (n <= 0) break;
      const b = buf.subarray(0, n);
      for (const [tag, kind] of [["6GCY", "ycg6"], ["01GY", "yg10"], ["5TXD", "dxt5"], ["1TXD", "dxt1"]]) if (b.indexOf(tag) >= 0) return kind;
      if (n < buf.length) break;
    }
  } catch (e) { /* нет файла */ } finally { if (fd) try { fs.closeSync(fd); } catch (e) { /* */ } }
  return "";
}
ipcMain.handle("ms-ff", async () => { await ffReady; return FFS ? { port: FFS.port, token: FFS.token } : null; });
ipcMain.handle("ms-ff-probe", (e, p) => {
  try {
    const ix = require("./vlp/engine/dxvpost.js").movIndex(String(p));
    if (!ix || !ix.gpu) return { ok: false, fourcc: ix && ix.fourcc };
    return { ok: true, size: require("fs").statSync(String(p)).size, fourcc: ix.fourcc, w: ix.w, h: ix.h, fps: ix.fps || 25, count: ix.count, kind: /^DX/.test(ix.fourcc) ? dxvKind(String(p)) : "" };
  } catch (err) { return { ok: false, error: String(err && err.message || err) }; }
});
const TC = createTranscoder(app, (e) => { for (const w of BrowserWindow.getAllWindows()) if (!w.isDestroyed()) w.webContents.send("ms-tc-ev", e); });
ipcMain.handle("ms-tc-avail", () => TC.available());
ipcMain.handle("ms-tc-start", (e, j) => TC.start({ id: String(j.id), src: String(j.src), fmt: String(j.fmt || "auto"), maxW: +j.maxW || 0, dir: j.dir ? String(j.dir) : "" }));
ipcMain.handle("ms-tc-cancel", (e, id) => TC.cancel(id));
const REPO = "slavahoh1976-ops/nalley"; // выпуски медиасервера: метки mediaserver-v<версия>

// видео без ограничений автозапуска и без «засыпания» в фоне
app.commandLine.appendSwitch("autoplay-policy", "no-user-gesture-required");
app.commandLine.appendSwitch("disable-renderer-backgrounding");
app.commandLine.appendSwitch("disable-background-timer-throttling");

const FIRST = app.requestSingleInstanceLock();
if (!FIRST) app.quit();

let main = null;
let pendingDisp = null;          // дисплей для следующего окна выхода
const outs = new Map();          // id дисплея → окно выхода

function displaysInfo() {
  const prim = screen.getPrimaryDisplay().id;
  const mine = main && !main.isDestroyed() ? screen.getDisplayMatching(main.getBounds()).id : prim;
  return screen.getAllDisplays().map((d, i) => ({
    id: String(d.id), index: i + 1, label: d.label || "Дисплей " + (i + 1),
    w: Math.round(d.bounds.width * (d.scaleFactor || 1)), h: Math.round(d.bounds.height * (d.scaleFactor || 1)),
    scale: d.scaleFactor || 1, hz: d.displayFrequency || 0, primary: d.id === prim, current: d.id === mine,
    busy: outs.has(String(d.id)), internal: !!d.internal
  }));
}

// окно выхода открывает сама страница (window.open('', 'msout-<id>')) — ей нужен прямой доступ к окну, чтобы рисовать кадры.
// Здесь окну задаются рамка, положение и поведение.
function outOptions(frameName) {
  const id = String(frameName).slice(6);
  const d = screen.getAllDisplays().find((x) => String(x.id) === id);
  if (!d) return null;
  const toSelf = !!(main && !main.isDestroyed() && screen.getDisplayMatching(main.getBounds()).id === d.id);
  const b = d.bounds;
  return { d, toSelf, opts: {
    x: b.x, y: b.y, width: b.width, height: b.height, show: false, frame: false, resizable: false, movable: false,
    minimizable: false, maximizable: false, fullscreenable: false, hasShadow: false, enableLargerThanScreen: true,
    skipTaskbar: !toSelf, focusable: toSelf, alwaysOnTop: !toSelf, backgroundColor: "#000000",
    title: "Выход — " + APP_TITLE, autoHideMenuBar: true,
    // движок C++: окно программы рисует кадр за кадром «за кадром», показывает его сам движок
    webPreferences: useNative() ? { backgroundThrottling: false, spellcheck: false, offscreen: { useSharedTexture: true }, offscreenUseSharedTexture: true }
      : { backgroundThrottling: false, spellcheck: false }
  }, native: useNative() };
}
function nativeOut(win, d) {
  const id = String(d.id), pr = screen.dipToScreenRect(null, d.bounds), hz = Math.max(24, Math.min(240, Math.round(d.displayFrequency || 60)));
  outs.set(id, win);
  try { NOUT.open(id, pr.x, pr.y, pr.width, pr.height); } catch (e) { return fallback(id, "движок не открыл окно: " + (e && e.message || e)); }
  const st = { got: 0, nt: 0, t0: Date.now() };
  NOUTS.set(id, st);
  win.webContents.setFrameRate(hz);
  st.hz = hz;
  win.webContents.on("paint", (e, dirty, img, tex) => {
    const T = tex || (e && e.texture);
    if (ENG_ON && NOUT.engine) { st.eng = (st.eng || 0) + 1; if (T) try { T.release(); } catch (er) { /* */ } return; }  // экран сейчас ведёт движок
    if (!T) { st.nt++; return; }
    try {
      const ti = T.textureInfo || {}, hb = ti.sharedTextureHandle || (ti.handle && (ti.handle.ntHandle || ti.handle.sharedTextureHandle));
      if (hb && NOUT.present(id, hb)) st.got++;
    } catch (er) { /* кадр пропущен */ } finally { try { T.release(); } catch (er) { /* */ } }
  });
  setTimeout(() => { if (NOUTS.get(id) === st && !st.got && !st.eng && !ENG_RUN && !win.isDestroyed()) fallback(id, st.nt ? "видеокарта не отдаёт общую текстуру" : (NOUT.info().err || "кадры не приходят")); }, 3000);
  win.on("closed", () => { if (outs.get(id) === win) outs.delete(id); if (NOUTS.get(id) === st) { NOUTS.delete(id); try { NOUT.close(id); } catch (e) { /* */ } } });
  try { globalShortcut.unregister("CommandOrControl+Shift+D"); globalShortcut.register("CommandOrControl+Shift+D", () => closeOutputs()); } catch (e) { /* занято */ }
}
// движок не справился — выход открывается окном программы, как раньше; программа сообщает причину
function fallback(id, why) {
  OUT_FAIL = why || "ошибка";
  try { NOUT && NOUT.close(id); } catch (e) { /* */ }
  NOUTS.delete(id);
  const w = outs.get(id); if (w && !w.isDestroyed()) w.close();
  if (main && !main.isDestroyed()) main.webContents.send("ms-out-fallback", { id, why: OUT_FAIL });
}
function placeOut(win, d, toSelf, native) {
  if (native) return nativeOut(win, d);
  const b = d.bounds, id = String(d.id);
  outs.set(id, win);
  win.setMenuBarVisibility(false);
  if (!toSelf) win.setAlwaysOnTop(true, "screen-saver");
  win.setBounds(b, false);
  if (toSelf) { win.show(); win.focus(); } else win.showInactive();
  setTimeout(() => { if (!win.isDestroyed()) win.setBounds(b, false); }, 150);
  setTimeout(() => { if (!win.isDestroyed()) win.setBounds(b, false); }, 600);
  if (!toSelf && main && !main.isDestroyed()) main.focus();
  win.on("closed", () => { if (outs.get(id) === win) outs.delete(id); });
  try { globalShortcut.unregister("CommandOrControl+Shift+D"); globalShortcut.register("CommandOrControl+Shift+D", () => closeOutputs()); } catch (e) { /* занято */ }
}
function closeOutputs() { ENG_ON = false; for (const w of outs.values()) if (!w.isDestroyed()) w.close(); outs.clear(); for (const id of NOUTS.keys()) { try { NOUT.close(id); } catch (e) { /* */ } } NOUTS.clear(); }
function hideLost() { for (const [id, w] of outs) if (!screen.getAllDisplays().some((d) => String(d.id) === id)) { if (!w.isDestroyed()) w.close(); outs.delete(id); } }

function createMain() {
  const wa = screen.getPrimaryDisplay().workArea;
  main = new BrowserWindow({
    x: wa.x, y: wa.y, width: Math.min(wa.width, 1600), height: Math.min(wa.height, 1000),
    minWidth: Math.min(1000, wa.width), minHeight: Math.min(620, wa.height),
    backgroundColor: "#0e1013", title: APP_TITLE, icon: ICON, show: false,
    webPreferences: { preload: PRELOAD, contextIsolation: false, nodeIntegration: false, nodeIntegrationInWorker: true, sandbox: false, spellcheck: false, backgroundThrottling: false }
  });
  main.once("ready-to-show", () => { main.maximize(); main.show(); });
  main.on("page-title-updated", (e) => { e.preventDefault(); main.setTitle(APP_TITLE); });
  main.webContents.setWindowOpenHandler(({ url, frameName }) => {
    if (/^msout-/.test(frameName || "")) {
      const o = outOptions(frameName);
      if (!o) return { action: "deny" };
      pendingDisp = o;
      return { action: "allow", overrideBrowserWindowOptions: o.opts };
    }
    if (/^https?:/i.test(url)) shell.openExternal(url);
    return { action: "deny" };
  });
  main.webContents.on("did-create-window", (win, det) => {
    if (/^msout-/.test(det.frameName || "") && pendingDisp) { const o = pendingDisp; pendingDisp = null; placeOut(win, o.d, o.toSelf, o.native); }
  });
  main.on("closed", () => { closeOutputs(); main = null; app.quit(); });
  main.loadFile(INDEX);
  if (process.env.MS_SELFTEST) selftest(process.env.MS_SELFTEST);
}

// Самопроверка для автосборки: MS_SELFTEST=<папка> — программа грузится, генераторы играют,
// выход встаёт ровно на дисплей 1 и показывает картинку, Ctrl+Shift+D гасит выход.
function selftest(dir) {
  const fs = require("fs");
  const rep = { ok: false };
  const done = () => { try { fs.mkdirSync(dir, { recursive: true }); fs.writeFileSync(path.join(dir, "selftest.json"), JSON.stringify(rep, null, 1)); } catch (e) { /* нет папки */ } app.exit(rep.ok ? 0 : 1); };
  setTimeout(() => { rep.timeout = true; done(); }, 100000);
  rep.console = [];
  main.webContents.on("console-message", (e, lvl, msg, line, src) => { if (rep.console.length < 30) rep.console.push(String(lvl) + " " + String(msg).slice(0, 300) + " @" + line); });
  main.webContents.once("did-finish-load", async () => {
    const js = (code) => main.webContents.executeJavaScript(code, true);
    const wait = (ms) => new Promise((r) => setTimeout(r, ms));
    try {
      await wait(2500);
      rep.step = "version"; rep.version = await js("__ms.version");
      rep.native = await js("__ms.native");
      rep.step = "layers"; rep.layers = await js("__ms.layerCount()");
      rep.playing = await js("__ms.playing()");
      rep.displays = displaysInfo().map((d) => d.index + ": " + d.label + " " + d.w + "x" + d.h);
      // проверка установки: вывод окнами программы (виртуальная машина без видеокарты); движок C++ проверяется отдельно (native-test)
      await js("__ms.pref('outEng','web');__ms.pref('playEng','web');window.PS_NATIVE.outEngine&&window.PS_NATIVE.outEngine('web');true");
      const d0 = screen.getAllDisplays()[0];
      rep.step = "output"; await js(`__ms.refreshDisplays().then(() => __ms.outOpen(${JSON.stringify(String(d0.id))})); true`);
      await wait(4000);
      const w = outs.get(String(d0.id));
      const near = (a, b) => ["x", "y", "width", "height"].every((k) => Math.abs(a[k] - b[k]) <= 2);
      rep.output = w && !w.isDestroyed() ? { visible: w.isVisible(), bounds: w.getBounds(), display: d0.bounds } : null;
      rep.outputOnDisplay = !!(rep.output && rep.output.visible && near(rep.output.bounds, d0.bounds));
      rep.step = "lit"; rep.outputLit = await js("__ms.outLit()");
      closeOutputs();
      await wait(800);
      rep.closed = outs.size === 0;
      rep.step = "idb"; rep.idb = await js("__ms.idbOk()");
      rep.step = "tc"; rep.tc = await require("./transcode").selfTest(app);
      rep.step = "nout"; rep.nout = NOUT ? (() => { try { return { loaded: true, test: NOUT.selftest(), info: NOUT.info() }; } catch (e) { return { loaded: true, error: String(e) }; } })() : { loaded: false, err: NOUT_ERR };
      rep.updateKind = updateKind();
      rep.ok = rep.native === true && rep.layers >= 1 && rep.playing >= 1 && rep.outputOnDisplay && rep.outputLit > 0 && rep.closed && rep.idb === true;
    } catch (e) { rep.error = String(e && e.stack || e); }
    done();
  });
}

ipcMain.handle("ms-displays-info", () => displaysInfo());
// Art-Net Timecode (OpTimeCode 0x9700) с пульта по сети, UDP 6454
// сеть: OSC, DMX (Art-Net, sACN) и Art-Net таймкод — модуль netio.js; Art-Net слушается одним сокетом
const { NetIO } = require("./netio");
const NET = new NetIO((ch, d) => { if (main && !main.isDestroyed()) main.webContents.send(ch, d); });
NET.version = app.getVersion();   // версия в ответе на ArtPoll
const NETCFG = { artnet: false, tc: false, sacn: [], tcIp: "", tcPort: 6454, tcFrom: "" };
ipcMain.handle("ms-artc-cfg", (e, c) => { c = c || {}; NETCFG.tcIp = String(c.ip || ""); NETCFG.tcPort = c.port | 0 || 6454; NETCFG.tcFrom = String(c.from || ""); return NET.dmxConfig(NETCFG); });
// брандмауэр Windows: правило на приём UDP порта Art-Net (спросит права администратора)
ipcMain.handle("ms-fw-check", (e, port) => new Promise((res) => { if (process.platform !== "win32") return res({ ok: true, na: true });
  try { const p = require("child_process").spawn("netsh", ["advfirewall", "firewall", "show", "rule", "name=Mediaserver Art-Net"], { windowsHide: true }); let o = ""; p.stdout.on("data", (b) => { o += b; }); p.on("close", () => res({ ok: o.includes(String(port | 0 || 6454)) })); p.on("error", () => res({ ok: false })); } catch (er) { res({ ok: false }); } }));
ipcMain.handle("ms-fw-allow", (e, port) => new Promise((res) => { if (process.platform !== "win32") return res({ ok: true });
  const pt = port | 0 || 6454, args = `advfirewall firewall add rule name="Mediaserver Art-Net" dir=in action=allow protocol=UDP localport=${pt} profile=any`;
  try { const p = require("child_process").spawn("powershell", ["-NoProfile", "-Command", `Start-Process netsh -ArgumentList '${args.replace(/'/g, "''")}' -Verb RunAs -WindowStyle Hidden -Wait`], { windowsHide: true }); p.on("close", (c) => res({ ok: c === 0 })); p.on("error", () => res({ ok: false })); } catch (er) { res({ ok: false }); } }));
ipcMain.handle("ms-artc", (e, on) => { NETCFG.tc = !!on; return NET.dmxConfig(NETCFG).then((i) => ({ ok: !on || i.artnet.on, err: i.artnet.err })); });
ipcMain.handle("ms-osc-cfg", (e, c) => NET.oscConfig(c || {}));
ipcMain.on("ms-osc-send", (e, addr, args) => { NET.oscSend(addr, args); });
ipcMain.handle("ms-dmx-cfg", (e, c) => { NETCFG.artnet = !!(c && c.artnet); NETCFG.sacn = (c && c.sacn) || []; return NET.dmxConfig(NETCFG); });
ipcMain.handle("ms-net-info", () => NET.info());
ipcMain.handle("ms-output-prep", () => true);
// движок воспроизведения C++ (msout.node: engine.*): запуск — только когда выходы уже получили кадр (устройство видеокарты известно)
ipcMain.handle("ms-eng", (e, cmd, arg) => {
  if (!NOUT || !NOUT.engine) return { ok: false, err: NOUT_ERR || "модуль движка не загружен" };
  try {
    if (cmd === "start") {
      // частота движка — по выходам; без выхода — по экрану программы (движок работает всегда, мониторы показывают его кадр)
      const fps = engFpsWant();
      ENG_FPS = fps;
      ENG_RUN = true;
      const r = NOUT.engine.start(Object.assign({ fps, ffmpeg: ffmpegPath(app) || "" }, arg || {}));
      if (NOUT.engine.feed) NOUT.engine.feed(ENG_ON);  // пока программа не включила движок — выход ведёт она
      if (!r || !r.ok) ENG_RUN = false;
      return r;
    }
    if (cmd === "active") { ENG_ON = !!arg; if (NOUT.engine.feed) NOUT.engine.feed(ENG_ON); return { ok: true }; }
    if (cmd === "stats") return Object.assign(NOUT.engine.stats(), { active: ENG_ON, fps: ENG_FPS, fpsWant: engFpsWant() });
    if (cmd === "preview") return NOUT.engine.preview ? NOUT.engine.preview(arg || 0) : null;
    if (cmd === "audio") return NOUT.engine.audio ? NOUT.engine.audio(arg || { on: false }) : { ok: false, err: "нет звука в движке" };
    if (cmd === "record") {  // запись выхода движка → файл в «Загрузки»
      if (!NOUT.engine.record) return { ok: false, err: "нет записи в движке" };
      const a = arg || {};
      if (!a.on) return NOUT.engine.record({ on: false });
      const d = new Date(), p2 = (n) => String(n).padStart(2, "0"), codec = a.codec || "h264";
      const name = `Медиасервер-запись-${d.getFullYear()}-${p2(d.getMonth() + 1)}-${p2(d.getDate())}_${p2(d.getHours())}-${p2(d.getMinutes())}-${p2(d.getSeconds())}${codec === "h264" ? ".mp4" : ".mov"}`;
      return NOUT.engine.record({ on: true, codec, path: require("path").join(app.getPath("downloads"), name), ffmpeg: ffmpegPath(app) || "" });
    }
    if (cmd === "recState") return NOUT.engine.record ? NOUT.engine.record({}) : { rec: false };
    if (cmd === "lineIn") return NOUT.engine.lineIn ? NOUT.engine.lineIn(arg || {}) : { ok: false, err: "нет входа в движке" };
    if (cmd === "lineState") return NOUT.engine.lineState ? NOUT.engine.lineState() : null;
    if (cmd === "inDevices") return NOUT.engine.inDevices ? NOUT.engine.inDevices() : [];
    if (cmd === "ndiSources") return NOUT.engine.ndiSources ? NOUT.engine.ndiSources(arg || 0) : { ok: false, err: "нет NDI в движке", list: [] };
    if (cmd === "ndiOut") return NOUT.engine.ndiOut ? NOUT.engine.ndiOut(arg || {}) : { ok: false, err: "нет NDI в движке" };
    if (cmd === "audioDevices") return NOUT.engine.audioDevices ? NOUT.engine.audioDevices() : [];
    if (cmd === "stop") { ENG_ON = false; ENG_RUN = false; NOUT.engine.stop(); return { ok: true }; }
  } catch (er) { ENG_ON = false; ENG_RUN = false; return { ok: false, err: String(er && er.message || er) }; }
  return { ok: false, err: "неизвестная команда" };
});
// звук клипа: огибающая громкости (240 точек 0..1) для волны на миниатюре; нет звука — null. По одному файлу за раз.
let WAVE_Q = Promise.resolve();
ipcMain.handle("ms-wave", (e, file) => (WAVE_Q = WAVE_Q.then(() => new Promise(async (res) => {
  const ff = ffmpegPath(app); if (!ff) return res({ peaks: null, err: "ffmpeg не найден в установке" }); if (!file) return res(null);
  let src = file, head = "";
  if (/\.mov$/i.test(String(file))) {  // DXV/HAP: ffmpeg читал бы весь тяжёлый файл — звук PCM берём из быстрого WAV
    try { const w = await audioWavFor(file); if (w && w.file) { src = w.file; head = require("child_process").spawnSync(ff, ["-hide_banner", "-i", String(file)], { windowsHide: true, timeout: 10000 }).stderr.toString(); } } catch (er) { /* */ }
  }
  const p = require("child_process").spawn(ff, ["-hide_banner", "-nostdin", "-i", src, "-vn", "-sn", "-ac", "2", "-ar", "2000", "-f", "s16le", "pipe:1"], { windowsHide: true });
  const parts = []; let got = 0, err = "";
  p.stderr.on("data", (b) => { if (err.length < 20000) err += b; });
  p.stdout.on("data", (b) => { if (got < 64e6) { parts.push(b); got += b.length; } });
  const t = setTimeout(() => { try { p.kill(); } catch (er) { /* */ } }, 60000);
  p.on("error", (e) => { clearTimeout(t); res({ peaks: null, err: "ffmpeg не запустился: " + (e && e.message || e) }); });
  p.on("close", (code) => {
    clearTimeout(t);
    const b = Buffer.concat(parts), n = Math.floor(b.length / 4);  // кадры: левый и правый канал по 16 бит
    // дорожки, как их видит ffmpeg: «Audio: aac (LC), 48000 Hz, stereo, …», «Video: h264 (High), yuv420p(…), 1080x1920, …, 59.94 fps»
    if (head) err = head + "\n" + err.replace(/Stream #\S+[^\n]*\n/g, "");  // дорожки — исходного файла
    const am = /Stream #\S+.*?Audio: ([^,\n]+), (\d+) Hz, ([^,\n]+)/.exec(err), vm = /Stream #\S+.*?Video: ([^,\n(]+)[^\n]*?, (\d{2,5}x\d{2,5})[^\n]*?, ([\d.]+) (?:fps|tbr)/.exec(err);
    const info = { audio: am ? { codec: am[1].trim(), hz: +am[2], ch: am[3].trim() } : null, video: vm ? { codec: vm[1].trim(), size: vm[2], fps: +vm[3] } : null };
    if (n < 200) {
      const noAudio = !am && /Output file .*does not contain any stream|matches no streams|does not contain any stream/.test(err);
      const tail = err.split("\n").map((x) => x.trim()).filter((x) => x && !/^(Stream|Metadata|Duration|Input|Output|Press|Stream mapping|\w+\s*:)/.test(x)).slice(-3).join(" ").slice(0, 240);
      return res({ peaks: null, info, err: noAudio ? "" : (tail || "ffmpeg не отдал звук (код " + code + ")") });
    }
    // волна (240 точек) и огибающая для индикатора: каждые 20 мс — пик левого и правого канала (0..255)
    const N = 240, out = new Array(N).fill(0), E = Math.ceil(n / 40), L = Buffer.alloc(E), R = Buffer.alloc(E);
    for (let i = 0; i < n; i++) {
      const l = Math.abs(b.readInt16LE(i * 4)) / 32768, r = Math.abs(b.readInt16LE(i * 4 + 2)) / 32768, k = Math.min(N - 1, Math.floor(i * N / n)), e = Math.floor(i / 40);
      const v = l > r ? l : r; if (v > out[k]) out[k] = v;
      const lq = Math.min(255, Math.round(l * 255)), rq = Math.min(255, Math.round(r * 255)); if (lq > L[e]) L[e] = lq; if (rq > R[e]) R[e] = rq;
    }
    if (info.audio == null) info.audio = { codec: "", hz: 0, ch: "" };
    res({ peaks: out.map((v) => Math.min(1, +(v * 1.15).toFixed(3))), env: { hz: 50, l: L.toString("base64"), r: R.toString("base64") }, info });
  });
})).catch(() => null)));
// диагностика: состояние программы + проба ffmpeg по каждому видео (как в движке) — файлом в «Загрузки»
ipcMain.handle("ms-diag", async (e, d, vids) => {
  try {
    const cp = require("child_process"), ff = ffmpegPath(app), run = (args, ms) => new Promise((res) => {
      let out = "", t0 = Date.now(); const p = cp.spawn(ff, args, { windowsHide: true });
      p.stderr.on("data", (b) => { if (out.length < 6000) out += b; }); p.stdout.on("data", () => {});
      const t = setTimeout(() => { try { p.kill(); } catch (er) { /* */ } out += "\n[прервано по времени]"; }, ms);
      p.on("error", (er) => { clearTimeout(t); res({ code: -1, ms: Date.now() - t0, log: "не запустился: " + er.message }); });
      p.on("close", (code) => { clearTimeout(t); res({ code, ms: Date.now() - t0, log: out.slice(-2500) }); });
    });
    const fs = require("fs");
    d.ffmpeg = { path: ff, есть: !!ff && fs.existsSync(ff) };
    if (ff) d.ffmpeg.version = (await run(["-hide_banner", "-version"], 8000)).log.slice(0, 200);
    try { d.gpu = app.getGPUInfo ? await app.getGPUInfo("basic") : null; } catch (er) { d.gpu = String(er); }
    d.пробы = [];
    for (const v of (vids || []).slice(0, 8)) {
      const w = v.w & ~1, h = v.h & ~1, vf = "scale=" + w + ":" + h + ":out_color_matrix=bt709:out_range=tv,format=nv12";
      const info = await run(["-hide_banner", "-i", v.path], 10000);
      const hw = await run(["-hide_banner", "-loglevel", "error", "-nostdin", "-hwaccel", "auto", "-i", v.path, "-an", "-sn", "-dn", "-map", "0:V:0?", "-fps_mode", "cfr", "-r", "25", "-vf", vf, "-pix_fmt", "nv12", "-frames:v", "50", "-f", "rawvideo", "-y", "NUL"], 20000);
      const sw = await run(["-hide_banner", "-loglevel", "error", "-nostdin", "-i", v.path, "-an", "-sn", "-dn", "-map", "0:V:0?", "-fps_mode", "cfr", "-r", "25", "-vf", vf, "-pix_fmt", "nv12", "-frames:v", "50", "-f", "rawvideo", "-y", "NUL"], 20000);
      const au = await run(["-hide_banner", "-loglevel", "error", "-nostdin", "-i", v.path, "-vn", "-sn", "-ac", "2", "-ar", "2000", "-t", "5", "-f", "s16le", "-y", "NUL"], 20000);
      d.пробы.push({ path: v.path, w, h, дорожки: info.log.split("\n").filter((x) => /Stream|Duration/.test(x)).map((x) => x.trim()).slice(0, 8), видео_hw: hw, видео_программно: sw, звук: au });
    }
    const file = path.join(app.getPath("downloads"), "Медиасервер-диагностика.json");
    fs.writeFileSync(file, JSON.stringify(d, null, 2));
    return { file };
  } catch (er) { return { err: String(er && er.message || er) }; }
});
// звук клипа DXV/HAP: дорожка — в WAV (один раз на файл, в папке временных файлов); играет программа рядом с картинкой
const AWAV = new Map();
ipcMain.handle("ms-audio-wav", (e, file) => audioWavFor(file));
// камеры и карты захвата (DirectShow) для движка: имена видеоустройств по ffmpeg
ipcMain.handle("ms-cams", () => new Promise((res) => {
  const ff = ffmpegPath(app); if (!ff) return res([]);
  try {
    const p = require("child_process").spawn(ff, ["-hide_banner", "-list_devices", "true", "-f", "dshow", "-i", "dummy"], { windowsHide: true });
    let err = ""; p.stderr.on("data", (b) => { if (err.length < 20000) err += b; });
    const t = setTimeout(() => { try { p.kill(); } catch (er) {} }, 5000);
    p.on("close", () => { clearTimeout(t); const out = []; for (const ln of err.split(/\r?\n/)) { const m = /"([^"]+)"\s*\(video\)/.exec(ln); if (m) out.push(m[1]); } res(out); });
    p.on("error", () => res([]));
  } catch (er) { res([]); }
}));
function audioWavFor(file) {
  const fs = require("fs"), crypto = require("crypto");
  let st; try { st = fs.statSync(String(file)); } catch (er) { return { err: "нет файла" }; }
  const key = crypto.createHash("md5").update(String(file) + "|" + st.size + "|" + st.mtimeMs).digest("hex").slice(0, 16);
  if (AWAV.has(key)) return AWAV.get(key);
  const dir = path.join(app.getPath("temp"), "mediaserver-audio"), out = path.join(dir, key + ".wav");
  const pr = new Promise((res) => {
    try { fs.mkdirSync(dir, { recursive: true }); } catch (er) { /* */ }
    if (fs.existsSync(out) && fs.statSync(out).size > 1000) return res({ file: out });
    // PCM (DXV/HAP из Alley) — прямо из файла, доли секунды даже на тяжёлых роликах; иначе — ffmpeg
    try { if (require("./movpcm.js").pcmToWav(String(file), out + ".part.wav")) { fs.renameSync(out + ".part.wav", out); return res({ file: out }); } } catch (er) { /* не вышло — ffmpeg */ }
    const ff = ffmpegPath(app); if (!ff) return res({ err: "ffmpeg не найден" });
    const tmp = out + ".part.wav"; let err = "";
    const p = require("child_process").spawn(ff, ["-hide_banner", "-loglevel", "error", "-nostdin", "-y", "-i", String(file), "-vn", "-sn", "-dn", "-map", "0:a:0", "-c:a", "pcm_s16le", "-ar", "48000", "-ac", "2", tmp], { windowsHide: true });
    p.stderr.on("data", (b) => { if (err.length < 4000) err += b; });
    p.on("error", (er) => res({ err: String(er.message || er) }));
    p.on("close", (code) => { try { if (code === 0) { fs.renameSync(tmp, out); return res({ file: out }); } } catch (er) { /* */ } res(/matches no streams|does not contain any stream/.test(err) ? { none: true } : { err: err.trim().split("\n").pop() || "код " + code }); });
  });
  AWAV.set(key, pr); pr.then((r) => { if (!r || !r.file) AWAV.delete(key); });
  return pr;
}
let ENG_FPS = 0;
function engFpsWant() {
  const st = [...NOUTS.values()];
  if (st.length) return Math.max(24, ...st.map((x) => x.hz || 60));
  try { return Math.max(24, Math.min(60, Math.round(require("electron").screen.getPrimaryDisplay().displayFrequency || 60))); } catch (er) { return 60; }  // без выхода — не чаще 60 к/с
}
ipcMain.on("ms-eng-pix", (e, id, w, h, px) => { try { if (NOUT && NOUT.engine && NOUT.engine.pix) NOUT.engine.pix(id, w, h, px); } catch (er) { /* */ } });
ipcMain.on("ms-eng-set", (e, m) => { try { if (NOUT && NOUT.engine) { const err = NOUT.engine.set(m); if (err && main && !main.isDestroyed()) main.webContents.send("ms-eng-err", err); } } catch (er) { /* */ } });
ipcMain.handle("ms-out-engine", (e, m) => { OUT_ENGINE = m === "native" ? "native" : "web"; if (OUT_ENGINE === "web") OUT_FAIL = ""; return { engine: OUT_ENGINE, available: !!NOUT, err: NOUT_ERR, fail: OUT_FAIL }; });
ipcMain.handle("ms-out-stats", () => {
  const o = { available: !!NOUT, err: NOUT_ERR, engine: OUT_ENGINE, fail: OUT_FAIL, info: null, outs: {} };
  if (NOUT) { try { o.info = NOUT.info(); for (const [id, st] of NOUTS) o.outs[id] = Object.assign({ got: st.got, noTex: st.nt }, NOUT.stats(id) || {}); } catch (e) { o.err = String(e); } }
  return o;
});
ipcMain.on("ms-output-close-all", () => closeOutputs());

// ---------- обновление ----------
const updateKind = () => MAC ? "mac" : process.env.PORTABLE_EXECUTABLE_DIR ? "portable" : "setup";
ipcMain.handle("ms-update-kind", () => updateKind());
function dlNode(url, tmp, onProg, hops) {
  const https = require("https"), fs = require("fs");
  return new Promise((res, rej) => {
    const rq = https.get(url, { headers: { "User-Agent": "Mediaserver/" + app.getVersion(), Accept: "application/octet-stream" }, timeout: 30000 }, (r) => {
      if (r.statusCode >= 300 && r.statusCode < 400 && r.headers.location) {
        r.resume();
        if ((hops || 0) > 6) return rej(new Error("слишком много переадресаций"));
        return dlNode(new URL(r.headers.location, url).toString(), tmp, onProg, (hops || 0) + 1).then(res, rej);
      }
      if (r.statusCode !== 200) { r.resume(); return rej(new Error("ответ сервера " + r.statusCode)); }
      const total = +r.headers["content-length"] || 0, w = fs.createWriteStream(tmp);
      let got = 0, last = 0;
      r.on("data", (d) => { got += d.length; const now = Date.now(); if (onProg && now - last > 200) { last = now; onProg(total ? got / total : -1); } });
      r.on("error", rej); w.on("error", rej);
      w.on("finish", () => (total && got !== total ? rej(new Error("файл скачался не целиком")) : res(got)));
      r.pipe(w);
    });
    rq.on("timeout", () => rq.destroy(new Error("нет ответа от сервера")));
    rq.on("error", rej);
  });
}
async function dlElectron(url, tmp, onProg) {
  const fs = require("fs");
  const r = await net.fetch(url, { redirect: "follow", credentials: "omit", headers: { "User-Agent": "Mediaserver/" + app.getVersion() } });
  if (!r.ok) throw new Error("ответ сервера " + r.status);
  const total = +r.headers.get("content-length") || 0, w = fs.createWriteStream(tmp), rd = r.body.getReader();
  let got = 0, last = 0;
  for (;;) {
    const { done, value } = await rd.read();
    if (done) break;
    if (!w.write(Buffer.from(value))) await new Promise((res) => w.once("drain", res));
    got += value.length;
    const now = Date.now();
    if (onProg && now - last > 200) { last = now; onProg(total ? got / total : -1); }
  }
  await new Promise((res, rej) => w.end((e) => (e ? rej(e) : res())));
  if (total && got !== total) throw new Error("файл скачался не целиком");
}
async function download(url, dest, onProg) {
  const fs = require("fs"), tmp = dest + ".part";
  try { await dlNode(url, tmp, onProg); }
  catch (e1) {
    try { await dlElectron(url, tmp, onProg); }
    catch (e2) { try { fs.unlinkSync(tmp); } catch (x) { /* нет файла */ } throw new Error("не скачалось: " + (e1.message || e1) + "; вторая попытка: " + (e2.message || e2)); }
  }
  fs.renameSync(tmp, dest);
  if (onProg) onProg(1);
  return dest;
}
function sha256File(f) {
  return new Promise((res, rej) => { const h = require("crypto").createHash("sha256"), s = require("fs").createReadStream(f); s.on("data", (d) => h.update(d)); s.on("end", () => res(h.digest("hex"))); s.on("error", rej); });
}
async function checkSha(f, want) {
  if (!/^[0-9a-f]{64}$/i.test(want || "")) return;
  const got = await sha256File(f);
  if (got.toLowerCase() !== want.toLowerCase()) { try { require("fs").unlinkSync(f); } catch (x) { /* уже нет */ } throw new Error("файл повреждён при скачивании (не сошлась контрольная сумма) — попробуйте ещё раз"); }
}
ipcMain.handle("ms-update", async (e, u) => {
  const { spawn } = require("child_process"), os = require("os");
  const name = String(u && u.name || "").replace(/[\\/:*?"<>|]/g, "_"), url = String(u && u.url || "");
  if (!url.startsWith("https://github.com/" + REPO + "/releases/download/mediaserver-v") || !name) throw new Error("неверная ссылка обновления");
  const prog = (p) => { try { e.sender.send("ms-update-progress", p); } catch (x) { /* окно закрыто */ } };
  const kind = updateKind();
  if (kind === "portable") {
    const f = await download(url, path.join(process.env.PORTABLE_EXECUTABLE_DIR, name), prog);
    await checkSha(f, u.sha256);
    spawn(f, [], { detached: true, stdio: "ignore" }).unref();
    setTimeout(() => app.quit(), 500);
    return "portable";
  }
  const f = await download(url, path.join(os.tmpdir(), name), prog);
  await checkSha(f, u.sha256);
  spawn(f, ["/S", "--updated", "--force-run"], { detached: true, stdio: "ignore" }).unref();
  setTimeout(() => app.quit(), 500);
  return "setup";
});

app.on("second-instance", () => { if (main) { if (main.isMinimized()) main.restore(); main.focus(); } });

app.whenReady().then(() => {
  if (!FIRST) return;
  Menu.setApplicationMenu(null);
  session.defaultSession.setPermissionRequestHandler((wc, perm, cb) => cb(true));
  session.defaultSession.setPermissionCheckHandler(() => true);
  session.defaultSession.on("will-download", (e, item) => { item.setSaveDialogOptions({ title: "Сохранить" }); });
  const notify = (kind, d) => { if (main && !main.isDestroyed()) main.webContents.send("ms-display-event", { kind, label: d ? (d.label || d.bounds.width + "×" + d.bounds.height) : "" }); };
  screen.on("display-removed", (e, d) => { hideLost(); notify("removed", d); });
  screen.on("display-added", (e, d) => notify("added", d));
  createMain();
});
app.on("window-all-closed", () => app.quit());
app.on("will-quit", () => { try { globalShortcut.unregisterAll(); } catch (e) { /* нет */ } });
