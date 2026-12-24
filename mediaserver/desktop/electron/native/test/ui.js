// Проверка связки на Windows: настоящая программа (main.js) + движок C++ ведёт выход. Без видеокарты общей текстуры нет,
// поэтому MS_ENG_NOWAIT: движок запускается, не дожидаясь кадра окна выхода.
process.env.MS_ENG_NOWAIT = '1';
const { app, BrowserWindow } = require('electron');
const path = require('path'), fs = require('fs');
const out = process.env.NUI_REPORT || path.join(__dirname, 'ui-report.json');
require(path.join(__dirname, '..', '..', 'main.js'));
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const rep = {};
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: rep.err || 'время вышло', ok: false }), null, 2)); app.exit(2); }, 110000);
app.whenReady().then(async () => {
  let w; for (let i = 0; i < 80 && !w; i++) { await sleep(250); w = BrowserWindow.getAllWindows().find((x) => /index\.html/.test(x.webContents.getURL())); }
  const errs = []; w.webContents.on('console-message', (e, lvl, msg) => { if (lvl >= 3) errs.push(msg.slice(0, 200)); });
  const js = (c) => w.webContents.executeJavaScript(c).catch((e) => { throw new Error('JS: ' + c.slice(0, 80)); });
  try {
    await sleep(3000);
    for (let k = 0; k < 40; k++) { if (await js(`__ms.setGpu('gpu')`)) break; await sleep(500); }
    rep.gpu = await js(`__ms.setGpu('gpu')`);
    const clip = path.join(__dirname, 'data', 'thq.mov');
    const mid = await js(`__ms.addPath(${JSON.stringify(clip)})`); await sleep(6000);
    await js(`__ms.putClip(0,1,${mid});__ms.putClip(1,1,${mid});__ms.col(1);1`); await sleep(2000);
    rep.ff = await js('__ms.ffState()');
    rep.outEng = await window_outEngine(js);
    await js(`__ms.pref('outEng','native');__ms.pref('playEng','cpp');1`);
    await js(`window.PS_NATIVE.outEngine('native')`);
    await js(`(async()=>{const d=await window.PS_NATIVE.displays();__ms.outOpen(d[0].id,null,true);return d.length})()`);
    await sleep(5000);
    rep.eng = await js('__ms.engState()');
    const st = await js(`window.PS_NATIVE.eng('stats')`);
    rep.stats = st && { active: st.active, ticks: st.ticks, overrun: st.overrun, renderMs: st.renderMs && +st.renderMs.toFixed(2), fps: st.fps, layers: (st.layers || []).map((l) => ({ id: l.id, shown: l.shown, count: l.count, wrong: l.wrong, of: l.ticks, late: l.late, err: l.err })) };
    const os = await js(`window.PS_NATIVE.outStats()`);
    rep.out = os && { engine: os.engine, fail: os.fail, outs: Object.fromEntries(Object.entries(os.outs || {}).map(([k, v]) => [k, { frames: v.frames, presents: v.presents, got: v.got }])) };
    rep.footer = await js(`[document.querySelector('#stCpp').textContent,document.querySelector('#stCppT').title]`);
    // эффект (каналы) на клип → экраны снова ведёт программа
    await js(`__ms.clipSet(0,1,'ch','1011');1`); await sleep(1500);
    rep.withFx = await js('__ms.engState()');
    const st2 = await js(`window.PS_NATIVE.eng('stats')`); rep.withFxActive = st2 && st2.active; rep.withFxLayers = st2 && (st2.layers || []).length;
    await js(`__ms.clipSet(0,1,'ch','1111');1`); await sleep(1500);
    const st3 = await js(`window.PS_NATIVE.eng('stats')`); rep.back = st3 && { active: st3.active, layers: (st3.layers || []).length };
    const L = (rep.stats && rep.stats.layers) || [];
    rep.ok = !!(rep.eng && rep.eng.on && rep.stats && rep.stats.active && L.length === 2 && L.every((l) => l.wrong <= 2 && !l.err) && rep.withFxActive === false && rep.back && rep.back.active && rep.back.layers === 2 &&
      rep.out && Object.values(rep.out.outs).some((o) => o.frames > 0));
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  rep.consoleErr = errs.slice(0, 6);
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.exit(0);
});
async function window_outEngine(js) { return js(`window.PS_NATIVE.outEngine('native')`); }
