// Проверка связки на Windows: настоящая программа (main.js) + движок C++ ведёт выход. Без видеокарты общей текстуры нет,
// поэтому MS_ENG_NOWAIT: движок запускается, не дожидаясь кадра окна выхода.
process.env.MS_ENG_NOWAIT = '1';
const { app, BrowserWindow } = require('electron');
const path = require('path'), fs = require('fs');
const out = process.env.NUI_REPORT || path.join(__dirname, 'ui-report.json');
require(path.join(__dirname, '..', '..', 'main.js'));
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const rep = {};
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: rep.err || 'время вышло', ok: false }), null, 2)); app.exit(2); }, 300000);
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
    // без выхода: движок должен работать сам, а монитор — получать его уменьшенный кадр
    await sleep(5000);
    { const a = await js('__ms.engState()'); await sleep(2000); const b = await js('__ms.engState()'); rep.noOut = Object.assign(b, { кадров_монитора_за_2с: b.pvSeq - a.pvSeq, кадров_программы_за_2с: b.fn - a.fn }); }
    rep.noOutStats = await js(`window.PS_NATIVE.eng('stats').then(s=>s&&{fps:s.fps,fpsWant:s.fpsWant,ticks:s.ticks,active:s.active})`);
    await js(`(async()=>{const d=await window.PS_NATIVE.displays();__ms.outOpen(d[0].id,null,true);return d.length})()`);
    await sleep(6000);
    rep.eng = await js('__ms.engState()');
    rep.withOutStats = await js(`window.PS_NATIVE.eng('stats').then(s=>s&&{fps:s.fps,fpsWant:s.fpsWant,ticks:s.ticks,active:s.active})`);
    const st = await js(`window.PS_NATIVE.eng('stats')`);
    rep.stats = st && { active: st.active, ticks: st.ticks, overrun: st.overrun, renderMs: st.renderMs && +st.renderMs.toFixed(2), fps: st.fps, layers: (st.layers || []).map((l) => ({ id: l.id, shown: l.shown, count: l.count, wrong: l.wrong, of: l.ticks, late: l.late, err: l.err })) };
    const os = await js(`window.PS_NATIVE.outStats()`);
    rep.out = os && { engine: os.engine, fail: os.fail, outs: Object.fromEntries(Object.entries(os.outs || {}).map(([k, v]) => [k, { frames: v.frames, presents: v.presents, got: v.got }])) };
    rep.footer = await js(`[document.querySelector('#stCpp').textContent,document.querySelector('#stCppT').title]`);
    // эффект (каналы) на клип → экраны снова ведёт программа
    await js(`__ms.clipSet(0,1,'ch','1011');1`); await sleep(1500);
    rep.withFx = await js('__ms.engState()');
    const st2 = await js(`window.PS_NATIVE.eng('stats')`); rep.withFxActive = st2 && st2.active; rep.withFxLayers = st2 && (st2.layers || []).length;
    await js(`__ms.clipSet(0,1,'fx',[{t:'posterize',on:true,n:'Постеризация',p:{n:5}},{t:'n_fire',on:true,n:'Огонь',p:Object.fromEntries(__ms.efx().n_fire.par.map(q=>[q[0],q[5]]))},{t:'blur',on:true,n:'Размытие',p:{v:4}}]);1`); await sleep(2500);
    const sf = await js(`window.PS_NATIVE.eng('stats')`); rep.withShaderFx = { active: sf && sf.active, layers: sf && (sf.layers || []).length, why: (await js('__ms.engState()')).why, renderMs: sf && sf.renderMs && +sf.renderMs.toFixed(2) };
    await js(`__ms.clipSet(0,1,'fx',[]);1`);
    await js(`__ms.clipSet(0,1,'ch','1111');1`); await sleep(1500);
    const st3 = await js(`window.PS_NATIVE.eng('stats')`); rep.back = st3 && { active: st3.active, layers: (st3.layers || []).length };
    // группа и маска: экраны по-прежнему ведёт движок C++
    rep.grp = await js(`__ms.grpNew(1)`); await sleep(1500);
    const sg = await js(`window.PS_NATIVE.eng('stats')`); rep.withGroup = { active: sg && sg.active, layers: sg && (sg.layers || []).length, why: (await js('__ms.engState()')).why };
    await js(`__ms.layerSet(1,'mask','luma');1`); await sleep(1500);
    const sm = await js(`window.PS_NATIVE.eng('stats')`); rep.withMask = { active: sm && sm.active, layers: sm && (sm.layers || []).length, why: (await js('__ms.engState()')).why };
    // генераторы и картинка — тоже движок: плазма (шейдер), текст (картинкой), PNG с диска
    await js(`__ms.layerSet(1,'mask','none');1`);
    const png = path.join(require('os').tmpdir(), 'ms-test.png'); fs.writeFileSync(png, makePng(64, 36));
    const src3 = {};
    for (const [nm, how] of [['Плазма', 'gen'], ['Текст', 'gen'], ['Тестовая сетка', 'gen'], ['png', 'img']]) {
      const m3 = how === 'gen' ? await js(`__ms.genMid(${JSON.stringify(nm)})`) : await js(`__ms.addPath(${JSON.stringify(png)})`);
      if (how === 'img') await sleep(2500);
      await js(`__ms.putClip(2,1,${m3});__ms.col(1);1`); await sleep(2500);
      const st4 = await js(`window.PS_NATIVE.eng('stats')`); const why = (await js('__ms.engState()')).why;
      src3[nm] = { mid: m3, active: st4 && st4.active, layers: st4 && (st4.layers || []).length, why };
    }
    rep.sources = src3;
    // бегущая строка: движок крутит полосу сам (не старый путь), картинка на выходе меняется
    { const mt = await js(`__ms.mediaId('Бегущая строка')`);
      await js(`__ms.putClip(2,1,${mt});__ms.col(1);1`); await sleep(3000);
      const e1 = await js('__ms.engState()'); await sleep(700); const e2 = await js('__ms.engState()');
      rep.ticker = { id: mt, on: e1.on, why: e1.why, px1: e1.pvPx, px2: e2.pvPx }; }
    // эффект на всю композицию (инверсия) и надпись FPS поверх: движок C++ остаётся включён, картинка инвертирована
    { await js(`__ms.compFx('pix');__ms.showFps(1);1`); await sleep(2500);
      const e1 = await js('__ms.engState()'); const st = await js(`window.PS_NATIVE.eng('stats')`);
      await js(`__ms.compFx('pix',false);__ms.showFps(0);1`); await sleep(1500);
      const e0 = await js('__ms.engState()');
      rep.compFx = { on: e1.on, why: e1.why, active: st && st.active, pxInv: e1.pvPx, pxNorm: e0.pvPx, whyAfter: e0.why }; }
    // видео H.264 со звуком (как у пользователя): должно идти движком (kind 4), а не старым путём
    { const ff = path.join(__dirname, '..', '..', 'ffmpeg', 'ffmpeg.exe'), mp4 = path.join(require('os').tmpdir(), 'ms-ui-av.mp4');
      require('child_process').execFileSync(ff, ['-y', '-loglevel', 'error', '-f', 'lavfi', '-i', 'testsrc2=s=1280x720:r=25:d=8', '-f', 'lavfi', '-i', 'sine=f=440:d=8', '-ac', '2', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-shortest', mp4]);
      const mv = await js(`__ms.addPath(${JSON.stringify(mp4)})`); await sleep(4000);
      await js(`__ms.putClip(2,1,${mv});__ms.col(1);1`);
      let waitSeen = 0; for (let i = 0; i < 50; i++) { const w = await js('__ms.engState().wait.length'); if (w > waitSeen) waitSeen = w; await sleep(40); }
      await sleep(2000);
      const st5 = await js(`window.PS_NATIVE.eng('stats')`), es = await js('__ms.engState()');
      rep.mp4 = { mid: mv, engOn: es.on, why: es.why, lite: es.lite, work: es.work, active: st5 && st5.active, waitSeen, layers: st5 && (st5.layers || []).map((l) => ({ id: l.id, err: l.err, shown: l.shown, vdecoded: l.vdecoded, vrestarts: l.vrestarts, late: l.late, wrong: l.wrong, ticks: l.ticks })),
        media: await js(`(()=>{const s=__ms.stateOf?__ms.stateOf():null;return JSON.stringify(s&&s.names||null).slice(0,300)})()`),
        footer: await js(`[document.querySelector('#stCpp').textContent,document.querySelector('#stCppT').title]`) };
      rep.decoders = require('child_process').spawnSync(ff, ['-hide_banner', '-decoders']).stdout.toString().split('\n').filter((x) => /\b(aac|mp3|mp3float|opus|vorbis|ac3|eac3|pcm_s16le|flac|h264|hevc|vp9|av1|libdav1d|prores|mpeg4|mjpeg|png)\b/.test(x)).map((x) => x.trim().slice(0, 40));
      rep.wave = await js(`window.PS_NATIVE.wave(${JSON.stringify(mp4)}).then(r=>({n:r&&r.peaks&&r.peaks.length,err:r&&r.err,info:r&&r.info,env:!!(r&&r.env)}))`);
      rep.aacDec = require('child_process').spawnSync(ff, ['-hide_banner', '-i', mp4, '-vn', '-f', 'null', '-']).stderr.toString().slice(-400);
      // DXV/HAP со звуком: звук должен играть рядом с картинкой
      { const hap = path.join(require('os').tmpdir(), 'ms-ui-hap.mov');
        require('child_process').execFileSync(ff, ['-y', '-loglevel', 'error', '-f', 'lavfi', '-i', 'testsrc2=s=640x360:r=25:d=8', '-f', 'lavfi', '-i', 'sine=f=440:d=8', '-ac', '2', '-c:v', 'hap', '-c:a', 'pcm_s16le', '-shortest', hap]);
        const mh = await js(`__ms.addPath(${JSON.stringify(hap)})`); await sleep(6000);
        await js(`__ms.putClip(2,1,${mh});__ms.col(1);1`); await sleep(5000);
        const a1 = await js('__ms.auState()'); await sleep(1500); const a2 = await js('__ms.auState()');
        rep.hapAudio = { a1: a1[2], a2: a2[2] }; }
      // DXV3 со звуком, как у пользователя (Resolume Alley: DXV3 + PCM): без альфы — кодер ffmpeg, с альфой — HAP Alpha → DXV3 своими силами
      { const cpx = require('child_process'), tmp = require('os').tmpdir(), res = {};
        rep.dxvEnc = /\bdxv\b/.test(cpx.spawnSync(ff, ['-hide_banner', '-encoders']).stdout.toString());
        const mk = [];
        if (rep.dxvEnc) { const f1 = path.join(tmp, 'ms-ui-dxv3.mov'); try { cpx.execFileSync(ff, ['-y', '-loglevel', 'error', '-f', 'lavfi', '-i', 'testsrc2=s=1280x720:r=25:d=10', '-f', 'lavfi', '-i', 'sine=f=440:d=10', '-ac', '2', '-c:v', 'dxv', '-format', 'dxt1', '-c:a', 'pcm_s16le', '-shortest', f1]); mk.push(['dxv3', f1]); } catch (e) { res.encErr = String(e.stderr || e).slice(0, 200); } }
        { const ha = path.join(tmp, 'ms-ui-hapa.mov'), f2 = path.join(tmp, 'ms-ui-dxv3a.mov');
          cpx.execFileSync(ff, ['-y', '-loglevel', 'error', '-f', 'lavfi', '-i', 'testsrc2=s=640x360:r=25:d=10,format=rgba', '-f', 'lavfi', '-i', 'sine=f=660:d=10', '-ac', '2', '-c:v', 'hap', '-format', 'hap_alpha', '-compressor', 'none', '-c:a', 'pcm_s16le', '-shortest', ha]);
          require(path.join(__dirname, '..', '..', 'vlp', 'engine', 'dxvpost.js')).hapAlphaToDxv(ha, f2); mk.push(['dxv3_alpha', f2]); }
        for (const [nm, f] of mk) {
          res[nm + '_дорожки'] = cpx.spawnSync(ff, ['-hide_banner', '-i', f]).stderr.toString().split('\n').filter((x) => /Stream/.test(x)).map((x) => x.trim().slice(0, 90));
          const mm = await js(`__ms.addPath(${JSON.stringify(f)})`); await sleep(6000);
          await js(`__ms.putClip(2,1,${mm});__ms.col(1);1`); await sleep(5000);
          const a1 = await js('__ms.auState()'); await sleep(2000); const a2 = await js('__ms.auState()');
          res[nm] = { a1: a1[2], a2: a2[2], идёт: !!(a1[2] && a2[2] && !a2[2].paused && a2[2].t > a1[2].t + 1.5 && Math.abs(a2[2].t - a2[2].v) < 0.15) };
        }
        rep.dxvAudio = res; }
      const os5 = await js(`window.PS_NATIVE.outStats()`); rep.mp4.out = os5 && Object.values(os5.outs || {}).map((v) => ({ frames: v.frames, presents: v.presents }));
    }
    const L = (rep.stats && rep.stats.layers) || [];
    rep.ok = !!(rep.compFx && rep.compFx.on && !rep.compFx.why && rep.compFx.active && rep.ticker && rep.ticker.on && !rep.ticker.why && rep.noOut && rep.noOut.on && rep.noOut.pvSeq > 0 &&  rep.eng && rep.eng.pvSeq > 0 && rep.dxvAudio && Object.keys(rep.dxvAudio).filter((k) => /^dxv3/.test(k) && !/_дорожки$/.test(k)).length >= 1 && Object.entries(rep.dxvAudio).filter(([k]) => /^dxv3/.test(k) && !/_дорожки$/.test(k)).every(([, v]) => v.идёт) && rep.eng && rep.eng.on && rep.stats && rep.stats.active && L.length === 2 && L.every((l) => l.wrong <= 2 && !l.err) && rep.withFxActive === true && rep.withFxLayers === 2 && rep.back && rep.back.active && rep.back.layers === 2 && rep.withGroup.active && Object.values(rep.sources).every((x) => x.active && x.layers >= 3) && rep.withShaderFx.active && rep.withShaderFx.layers === 2 && rep.withGroup.layers === 2 && rep.withMask.active && rep.withMask.layers === 2 &&
      rep.out && Object.values(rep.out.outs).some((o) => o.frames > 0));
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  rep.consoleErr = errs.slice(0, 6);
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.exit(0);
});
async function window_outEngine(js) { return js(`window.PS_NATIVE.outEngine('native')`); }

// маленький PNG (RGBA) без сторонних библиотек: градиент с прозрачностью
function makePng(w, h) {
  const zlib = require('zlib'), raw = Buffer.alloc((w * 4 + 1) * h);
  for (let y = 0; y < h; y++) { raw[y * (w * 4 + 1)] = 0; for (let x = 0; x < w; x++) { const k = y * (w * 4 + 1) + 1 + x * 4; raw[k] = x * 4; raw[k + 1] = y * 7; raw[k + 2] = 200; raw[k + 3] = x < 8 ? 0 : 255; } }
  const crc = (b) => { let c = ~0; for (const v of b) { c ^= v; for (let i = 0; i < 8; i++) c = (c >>> 1) ^ (0xEDB88320 & -(c & 1)); } return ~c >>> 0; };
  const chunk = (t, d) => { const len = Buffer.alloc(4); len.writeUInt32BE(d.length); const td = Buffer.concat([Buffer.from(t), d]); const c = Buffer.alloc(4); c.writeUInt32BE(crc(td)); return Buffer.concat([len, td, c]); };
  const ih = Buffer.alloc(13); ih.writeUInt32BE(w, 0); ih.writeUInt32BE(h, 4); ih[8] = 8; ih[9] = 6;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ih), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]);
}
