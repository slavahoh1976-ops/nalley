// Проверка видео не DXV/HAP в движке C++ (Windows): тестовое H.264 (каждый кадр — свой цвет) → ffmpeg в движке → композиция → снимок.
// По цвету снимка — номер показанного кадра; сверяется с тем, что движок считает показанным, и с часами.
const { app } = require('electron');
const path = require('path'), fs = require('fs'), cp = require('child_process');
const R = require('./compref.js');
const out = process.env.NVID_REPORT || path.join(__dirname, 'vid-report.json');
const rep = {};
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
setTimeout(() => { fs.writeFileSync(out, JSON.stringify(Object.assign(rep, { err: rep.err || 'время вышло', ok: false }), null, 2)); app.exit(2); }, 110000);
const col = (n) => [(n * 37) % 200 + 30, (n * 71) % 200 + 30, (n * 113) % 200 + 30];  // цвет кадра n (без краёв диапазона)
app.whenReady().then(async () => {
  try {
    const N = require(path.join(__dirname, '..', 'build', 'Release', 'msout.node'));
    const ff = path.join(__dirname, '..', '..', 'ffmpeg', 'ffmpeg.exe');
    const mp4 = path.join(require('os').tmpdir(), 'ms-vid.mp4'), COUNT = 100, FPS = 25;
    // кадры по цветам: raw RGB на вход ffmpeg
    const raw = Buffer.alloc(64 * 36 * 3 * COUNT); for (let n = 0; n < COUNT; n++) { const c = col(n); for (let i = 0; i < 64 * 36; i++) raw.set(c, (n * 64 * 36 + i) * 3); }
    const enc = (args) => cp.execFileSync(ff, ['-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '64x36', '-r', String(FPS), '-i', '-', ...args, '-pix_fmt', 'yuv420p', '-g', '10', mp4], { input: raw });
    try { enc(['-c:v', 'libx264', '-preset', 'veryfast', '-qp', '0']); rep.codec = 'h264'; } catch (e) { enc(['-c:v', 'mpeg4', '-q:v', '1']); rep.codec = 'mpeg4'; }
    rep.mp4 = fs.statSync(mp4).size;
    const W = 160, H = 90;
    rep.start = N.engine.start({ w: W, h: H, fps: 30, warp: true, ffmpeg: ff });
    N.open('v', 0, 0, W, H);
    const L = (extra) => [Object.assign({ id: 1, kind: 4, path: mp4, sw: 64, sh: 36, vfps: FPS, vcount: COUNT, rate: 1, loop: 0, inv: R.layerInv(W, H, 0, 0, 0, W / 64, H / 36), q: [-32, -18, 64, 36], a: 1, bm: 0 }, extra)];
    rep.set1 = N.engine.set({ w: W, h: H, dark: 0, layers: L({ pos: 0 }) });
    const check = async (name) => {
      await sleep(2500);
      const st = N.engine.stats(0.4), sn = N.engine.snapshot();
      const l = st.layers && st.layers[0];
      let idx = -1;
      if (sn) { const k = (45 * W + 80) * 4, p = [sn.px[k], sn.px[k + 1], sn.px[k + 2]]; let be = 1e9; for (let n = 0; n < COUNT; n++) { const c = col(n), e = Math.abs(c[0] - p[0]) + Math.abs(c[1] - p[1]) + Math.abs(c[2] - p[2]); if (e < be) { be = e; idx = n; } } rep[name + '_ошибка_цвета'] = be; rep[name + '_точка'] = p; }
      rep[name] = { по_цвету: idx, движок_показал: sn && sn.shown && (sn.shown[3] ?? sn.shown[1]), не_тот_кадр: l && l.wrong, из: l && l.ticks, опозданий: l && l.late, err: l && l.err, перезапусков: l && l.vrestarts, распаковано: l && l.vdecoded };
    };
    await check('ход');
    rep.set2 = N.engine.set({ layers: L({ pos: 3.0 }) });   // перемотка на 3 с (кадр 75)
    await check('перемотка');
    rep.set3 = N.engine.set({ layers: L({ rate: 2 }) });    // вдвое быстрее, по кругу
    await check('x2');
    // живой вход (как камера): ffmpeg в реальном времени, движок показывает самый свежий кадр
    { N.engine.set({ w: W, h: H, dark: 0, layers: [{ id: 71, kind: 6, path: 'live:-re -f lavfi -i testsrc2=size=160x120:rate=25', sw: 64, sh: 36, vfps: 30, vcount: 1, rate: 1, loop: 0, play: true, inv: R.layerInv(W, H, 0, 0, 0, W / 64, H / 36), q: [-32, -18, 64, 36], a: 1, bm: 0 }] });
      await sleep(3000); const st = N.engine.stats(0.4), l = st.layers && st.layers.find((x) => x.id === 71), sn = N.engine.snapshot();
      let lit = 0; if (sn) for (let i = 0; i < sn.px.length; i += 400) lit += sn.px[i] + sn.px[i + 1] + sn.px[i + 2] > 60 ? 1 : 0;
      rep.живой = { распаковано: l && l.vdecoded, err: l && l.err, светлых: lit }; }
    // запись выхода: 2 с H.264 → файл с видео и звуком (звук сводит движок сам, звуковой карты нет)
    { N.engine.set({ w: W, h: H, dark: 0, layers: L({ pos: 0 }) }); await sleep(500);
      const out = path.join(require('os').tmpdir(), 'ms-rec-test.mp4'); try { fs.unlinkSync(out); } catch (e) {}
      const r1 = N.engine.record({ on: true, path: out, codec: 'h264', ffmpeg: ff }); await sleep(2000); const r2 = N.engine.record({ on: false });
      let probe = ''; try { probe = cp.spawnSync(ff, ['-hide_banner', '-i', out]).stderr.toString(); } catch (e) {}
      let nfr = 0; try { const pr = cp.spawnSync(ff.replace(/ffmpeg(\.exe)?$/i, 'ffprobe$1'), ['-v', 'error', '-count_frames', '-select_streams', 'v:0', '-show_entries', 'stream=nb_read_frames', '-of', 'csv=p=0', out]); nfr = +String(pr.stdout).trim() || 0; } catch (e) {}
      if (!nfr) { const m = /frame=\s*(\d+)/.exec(cp.spawnSync(ff, ['-hide_banner', '-i', out, '-f', 'null', '-']).stderr.toString()); nfr = m ? +m[1] : 0; }
      rep.запись = { старт: r1 && r1.ok, err: (r1 && r1.err) || (r2 && r2.err), файл: fs.existsSync(out) ? fs.statSync(out).size : 0, кадров: nfr, звук: /Audio:/.test(probe), видео: /Video: h264/.test(probe), пропущено: r2 && r2.dropped }; }
    rep.set4 = N.engine.set({ layers: L({ pos: 5.0, rate: -1 }) });  // назад (H.264): отрезками через ffmpeg
    await check('назад');
    // как у пользователя: видео со звуком (AAC стерео) и обложкой первой дорожкой — движок должен показать тот же кадр
    { const av = mp4.replace(/\.mp4$/, '_av.mp4'), png = mp4.replace(/\.mp4$/, '_cov.png');
      cp.execFileSync(ff, ['-y', '-loglevel', 'error', '-f', 'lavfi', '-i', 'color=c=white:s=32x32', '-frames:v', '1', png]);
      cp.execFileSync(ff, ['-y', '-loglevel', 'error', '-i', png, '-i', mp4, '-f', 'lavfi', '-i', 'sine=f=440:d=4:sample_rate=48000', '-filter_complex', '[2]aformat=channel_layouts=stereo[a]', '-map', '0:v', '-map', '1:v', '-map', '[a]', '-c:v:0', 'png', '-disposition:v:0', 'attached_pic', '-c:v:1', 'copy', '-c:a', 'aac', '-t', '4', av]);
      rep.av_дорожки = cp.spawnSync(ff, ['-hide_banner', '-i', av]).stderr.toString().split('\n').filter((x) => /Stream/.test(x)).map((x) => x.trim());
      N.engine.set({ layers: L({ id: 3, path: av, pos: 1.0 }) });
      await check('со_звуком'); }
    // как у пользователя: несколько видео сразу, перемотки и смена клипов — движок не должен зависать (каждая смена — быстро)
    { const t0 = Date.now(); let worst = 0;
      for (let k = 0; k < 12; k++) {
        const a = Date.now();
        N.engine.set({ layers: [...L({ id: 10 + (k % 3), pos: (k * 0.7) % 3 }), ...L({ id: 20 + (k % 2), pos: (k * 1.3) % 3, q: [-16, -9, 32, 18] })] });
        worst = Math.max(worst, Date.now() - a);
        await sleep(300);
      }
      const a = Date.now(); N.engine.set({ layers: [] }); worst = Math.max(worst, Date.now() - a);
      rep['много_видео'] = { худшая_смена_мс: worst, всего_мс: Date.now() - t0 }; }
    // как у пользователя: 1920×1080, 59,94 к/с, ~40 Мбит/с H.264 со звуком — движок должен успевать (мало «не тот кадр» и перезапусков)
    { const hd = mp4.replace(/\.mp4$/, '_hd.mp4');
      cp.execFileSync(ff, ['-y', '-loglevel', 'error', '-f', 'lavfi', '-i', 'testsrc2=s=1920x1080:r=60000/1001:d=12', '-f', 'lavfi', '-i', 'sine=f=440:d=12', '-ac', '2', '-c:v', 'libx264', '-preset', 'ultrafast', '-b:v', '40M', '-pix_fmt', 'yuvj420p', '-c:a', 'aac', '-shortest', hd]);
      const HF = 60000 / 1001, HN = Math.round(12 * HF);
      const LH = (extra) => [Object.assign({ id: 30, kind: 4, path: hd, sw: 1920, sh: 1080, vfps: HF, vcount: HN, rate: 1, loop: 0, inv: R.layerInv(W, H, 0, 0, 0, W / 1920, H / 1080), q: [-960, -540, 1920, 1080], a: 1, bm: 0 }, extra)];
      N.engine.set({ layers: LH({ pos: 0 }) }); await sleep(1500); N.engine.stats(0.4);
      await sleep(4000); const s1 = N.engine.stats(0.4), l1 = (s1.layers || [])[0] || {};
      rep['hd60'] = { не_тот_кадр: l1.wrong, из: l1.ticks, опозданий: l1.late, перезапусков: l1.vrestarts, распаковано: l1.vdecoded, err: l1.err, показан: l1.shown };
      N.engine.set({ layers: LH({ pos: 6 }) }); await sleep(3000); const s2 = N.engine.stats(0.4), l2 = (s2.layers || [])[0] || {};
      rep['hd60_перемотка'] = { не_тот_кадр: l2.wrong, из: l2.ticks, опозданий: l2.late, перезапусков: l2.vrestarts, показан: l2.shown, ждём: Math.round(9 * HF) };
    }
    // монитор программы: уменьшенный кадр движка — сколько новых кадров за 2 с (движок ~60 к/с, кадр монитора — каждый 2-й такт)
    { N.engine.set({ layers: L({ id: 40, pos: 0 }) }); await sleep(500);
      let seq = 0, got = 0, w = 0; const t0 = Date.now();
      while (Date.now() - t0 < 2000) { const r = N.engine.preview({ w: 640, h: 360, every: 2, since: seq }); if (r) { got++; seq = r.seq; w = r.w; } await sleep(10); }
      rep['монитор'] = { кадров_за_2с: got, ширина: w }; }
    // битый файл: движок должен отказаться (err), а не показывать чёрное
    const bad = mp4.replace(/\.mp4$/, '_bad.mp4'); fs.writeFileSync(bad, Buffer.alloc(50000, 7));
    N.engine.set({ layers: L({ id: 2, path: bad }) });
    await sleep(5000);
    { const st = N.engine.stats(0.4), l = st.layers && st.layers.find((x) => x.id === 2) || (st.layers && st.layers[0]); rep['битый'] = { err: l && l.err }; }
    N.engine.stop(); N.close('v');
    const ok1 = (x) => x && x.по_цвету >= 0 && Math.abs(x.по_цвету - x.движок_показал) <= 1;
    rep.ok = !!(rep['запись'] && rep['запись'].кадров > 30 && rep['запись'].видео && rep['запись'].звук) && !!(rep['живой'] && rep['живой'].распаковано > 30 && !rep['живой'].err && rep['живой'].светлых > 50) && ok1(rep['назад']) && rep['назад'].не_тот_кадр <= rep['назад'].из * 0.3 && !rep['назад'].err && ok1(rep['ход']) && ok1(rep['перемотка']) && ok1(rep['x2']) && rep['ход_ошибка_цвета'] < 20 && rep['ход'].не_тот_кадр <= rep['ход'].из * 0.15 && rep['ход'].перезапусков <= 3 && !!(rep['битый'] && rep['битый'].err) && ok1(rep['со_звуком']) && !rep['со_звуком'].err && rep['много_видео'].худшая_смена_мс < 3000 && rep['монитор'].кадров_за_2с >= 20;
  } catch (e) { rep.err = String(e && e.stack || e); rep.ok = false; }
  fs.writeFileSync(out, JSON.stringify(rep, null, 2)); console.log(JSON.stringify(rep)); app.exit(0);
});
