// Проверка распаковщика C++ (msdec.node) на Windows: каждый кадр сверяется с распаковкой на JS (texdec.js) байт в байт,
// битые кадры должны отбраковываться обоими. Плюс загрузка модуля в фоновом потоке окна — как в программе.
const { app, BrowserWindow } = require("electron");
const path = require("path"), fs = require("fs"), crypto = require("crypto");
const out = process.env.NDEC_REPORT || path.join(__dirname, "dec-report.json");
const V = path.join(__dirname, "..", "..", "vlp"), DATA = path.join(__dirname, "data"), MOD = path.join(__dirname, "..", "build", "Release", "msdec.node");
const rep = { electron: process.versions.electron };
let D;
try { D = require(MOD); rep.loaded = true; rep.selftest = D.selftest(); } catch (e) { rep.loaded = false; rep.err = String(e); }
require(path.join(V, "texdec.js")); const TD = globalThis.TexDec;
const { movIndex } = require(path.join(V, "engine", "dxvpost.js"));
const hash = (t) => { if (!t) return "ERR"; const h = crypto.createHash("sha1"); h.update(t.fmt + t.tw + "x" + t.th); for (const k of ["data", "chroma", "alpha"]) if (t[k]) h.update(Buffer.from(t[k].buffer, t[k].byteOffset, t[k].byteLength)); return h.digest("hex").slice(0, 16); };
const js = (fc, pk, w, h) => { try { return TD.decoderFor(fc)(pk, w, h); } catch (e) { return null; } };
const nat = (fc, pk, w, h) => { try { return D.decodePacket(fc, pk, w, h); } catch (e) { return null; } };
function movs() {
  const r = {};
  for (const f of ["th1.mov", "thq.mov", "thA.mov"]) {
    const file = path.join(DATA, f), ix = movIndex(file), fd = fs.openSync(file, "r"), K = 2, N = 4;
    const hs = D.open(file, 0, K), H = [hs, D.open(file, 0, K)]; let same = 0, diff = 0, ahead = 0;
    for (let b = 0, i = 0; i < ix.count; b++, i += N) {
      const g = D.get(H[b % K].h, i, N, 1); ahead += g.st.ahead;
      for (const t of g.frames) { const pk = Buffer.alloc(ix.sizes[t.i]); fs.readSync(fd, pk, 0, pk.length, ix.offs[t.i]); hash(t) === hash(js(ix.fourcc, new Uint8Array(pk), ix.w, ix.h)) ? same++ : diff++; }
      const t0 = Date.now(); while (Date.now() - t0 < 15); // дать время чтению наперёд
    }
    H.forEach((x) => D.close(x.h)); fs.closeSync(fd);
    r[f] = { fourcc: ix.fourcc, count: ix.count, same, diff, ahead, fmt: hs.fourcc };
  }
  return r;
}
function packets() {
  const r = {}, list = [["g_dxt1_0.bin", "DXD3", 64, 64], ["g_dxt5_1.bin", "DXD3", 256, 128], ["gm_dxt5_0.bin", "DXD3", 64, 64], ["hq6.bin", "DXD3", 256, 144], ["hq10.bin", "DXD3", 256, 144], ["m_hq6.bin", "DXD3", 256, 144], ["lz.bin", "DXDI", 128, 64]];
  for (const [f, fc, w, h] of list) {
    const b = fs.readFileSync(path.join(DATA, f)); let p = 0, same = 0, diff = 0, ok = 0;
    while (p + 4 <= b.length) { const n = b.readUInt32LE(p); p += 4; const pk = new Uint8Array(b.buffer, b.byteOffset + p, n).slice(); p += n; const a = hash(nat(fc, pk, w, h)), c = hash(js(fc, pk, w, h)); a === c ? same++ : diff++; if (a !== "ERR") ok++; }
    r[f] = { same, diff, decoded: ok };
  }
  return r;
}
function bench() {
  const file = path.join(DATA, "thq.mov"), ix = movIndex(file), fd = fs.openSync(file, "r"), P = [];
  for (let i = 0; i < ix.count; i++) { const b = Buffer.alloc(ix.sizes[i]); fs.readSync(fd, b, 0, b.length, ix.offs[i]); P.push(new Uint8Array(b)); }
  const run = (f) => { const t0 = performance.now(); let n = 0; while (performance.now() - t0 < 600) for (const p of P) { f(ix.fourcc, p, ix.w, ix.h); n++; } return +((performance.now() - t0) / n).toFixed(3); };
  return { "HAP Q 320×180 мс/кадр": { cpp: run(nat), js: run(js) } };
}
app.whenReady().then(async () => {
  if (D) {
    try { rep.movs = movs(); } catch (e) { rep.movsErr = String(e.stack || e); }
    try { rep.packets = packets(); } catch (e) { rep.packetsErr = String(e.stack || e); }
    try { rep.bench = bench(); } catch (e) { rep.benchErr = String(e); }
    // фоновый поток окна (как texdec-worker в программе)
    const win = new BrowserWindow({ show: false, webPreferences: { nodeIntegrationInWorker: true, contextIsolation: false, sandbox: false } });
    const code = `const D=require(${JSON.stringify(MOD)});const h=D.open(${JSON.stringify(path.join(DATA, "th1.mov"))},64*2**20,1);const r=D.get(h.h,0,8,1);const q=D.get(h.h,8,8,1);postMessage({n:r.frames.length+q.frames.length,fmt:r.frames[0].fmt,ahead:q.st.ahead,hit:q.st.hit});D.close(h.h);`;
    fs.writeFileSync(path.join(__dirname, "w.js"), code);
    fs.writeFileSync(path.join(__dirname, "w.html"), "<!doctype html><body>");
    await win.loadFile(path.join(__dirname, "w.html"));
    rep.worker = await win.webContents.executeJavaScript(`new Promise(res=>{const w=new Worker('w.js');w.onmessage=e=>res(e.data);w.onerror=e=>res({err:String(e.message||e.type)});setTimeout(()=>res({err:'timeout'}),8000)})`).catch((e) => ({ err: String(e) }));
  }
  const all = [...Object.values(rep.movs || {}), ...Object.values(rep.packets || {})];
  rep.ok = !!(D && all.length === 10 && all.every((x) => x.diff === 0) && rep.worker && rep.worker.n === 16);
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.quit();
});
