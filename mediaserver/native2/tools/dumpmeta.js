// Выгрузка описаний эффектов и генераторов из программы 1.0.x (index.html) → meta.json. Запуск: node dumpmeta.js
// Нужен playwright и Chrome. Страница — временная копия с одной строкой, отдающей EFX/GEN/ENGFX/ENGGEN наружу.
const { chromium } = require('playwright');
const fs = require('fs'), path = require('path');
const root = path.resolve(__dirname, '../..'), tmp = path.join(root, '_dump.html');
{ const s = fs.readFileSync(path.join(root, 'index.html'), 'utf8'); const i = s.indexOf('window.__ms={scrTest'); fs.writeFileSync(tmp, s.slice(0, i) + 'window.__X=()=>({EFX,GEN,ENGFX,ENGGEN});\n' + s.slice(i)); }
(async () => {
  const b = await chromium.launch({ executablePath: process.env.CHROME || '/usr/bin/google-chrome', args: ['--no-sandbox'] });
  const p = await b.newPage();
  p.on('pageerror', e => console.error('pageerror', String(e).slice(0, 150)));
  await p.goto('file://' + tmp); await p.waitForTimeout(2500);
  const d = await p.evaluate(() => { const {EFX,GEN,ENGFX,ENGGEN}=window.__X();
    const par = a => (a || []).map(q => ({ id: q[0], l: q[1], mn: q[2], mx: q[3], opt: Array.isArray(q[4]) ? q[4].map(o => [String(o[0]), String(o[1])]) : null, st: q[4], def: q[5], t: q[6], x: q[7] || '' }));
    const fx = Object.entries(EFX).map(([k, E]) => ({ k, n: E.n, en: E.en, cat: E.cat || '', gl: !!E.gl, eng: !!ENGFX[k], engP: ENGFX[k] ? String(ENGFX[k].P) : '', engC0: ENGFX[k] && ENGFX[k].C0 ? String(ENGFX[k].C0) : '', engSt: ENGFX[k] ? ENGFX[k].st || '' : '', st: E.st || '', diff: !!E.diff, sim: !!E.sim, pre2: !!E.pre2, pre: (E.pre || []).map(q => [String(q[0]), Object.entries(q[1] || {}).map(([a, b]) => a + '=' + b).join(';')]), par: par(E.par) }));
    const gen = GEN.map(g => ({ n: g.name, cat: g.cat, pre: (g.pre || []).map(q => [String(q[0]), Object.entries(q[1] || {}).map(([a, b]) => a + '=' + b).join(';')]), eng: !!ENGGEN[g.name], P: ENGGEN[g.name] ? String(ENGGEN[g.name].P) : '', C0: ENGGEN[g.name] && ENGGEN[g.name].C0 ? String(ENGGEN[g.name].C0) : '', C1: ENGGEN[g.name] && ENGGEN[g.name].C1 ? String(ENGGEN[g.name].C1) : '', par: par(g.par) }));
    const extra = Object.keys(ENGFX).filter(k => !EFX[k]);
    return { fx, gen, extra };
  });
  fs.unlinkSync(tmp); fs.writeFileSync(path.join(__dirname, 'meta.json'), JSON.stringify(d, null, 1));
  console.log(d.fx.length, d.gen.length, d.extra, d.gen.map(g => g.n + (g.eng ? '*' : '')).join(', '));
  await b.close();
})();
