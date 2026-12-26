// meta.json → ../src/fxmeta.hpp: таблица эффектов и генераторов для «Медиасервера 2». Запуск: node genmeta.js
const fs = require('fs'), path = require('path');
const d = JSON.parse(fs.readFileSync(path.join(__dirname, 'meta.json'), 'utf8'));
const have = new Set([...fs.readFileSync(path.join(__dirname, '../../desktop/electron/native/core/fxgen.hpp'), 'utf8').matchAll(/\{"([^"]+)", "(?:fx|eng|gen)"/g)].map(m => m[1]));
const S = v => JSON.stringify(String(v ?? ''));
const N = v => { const x = +v; if (!Number.isFinite(x)) return '0.f'; const s = String(x); return (/[.e]/.test(s) ? s : s + '.') + 'f'; };
const T = { 'u%': 'p', deg: 'd', px: 'n', n: 'n', color: 'c', sel: 's', chk: 'b' };
const par = (q) => `{${S(q.id)},${S(q.l)},${N(q.mn)},${N(q.mx)},${N(q.t === 'sel' || q.t === 'color' || q.t === 'chk' ? 0 : q.st || 1)},${N(q.t === 'chk' ? (q.def ? 1 : 0) : q.def)},'${T[q.t] || 'n'}',${S(q.t === 'sel' || q.t === 'color' ? q.def : '')},${S((q.opt || []).map(o => o[0] + '\t' + o[1]).join('\n'))},${q.x === 'eng'}}`;
let o = '// Создано tools/genmeta.js из описаний программы 1.0.x — не править вручную.\n#pragma once\nnamespace m2 {\n';
o += "struct PDef { const char* id; const char* l; float mn, mx, step, def; char t; const char* sdef; const char* opt; bool eng; };  // t: p — %, d — градусы, n — число, c — цвет, s — выбор, b — флажок\n";
o += 'struct FxDef { const char* k; const char* key; const char* n; const char* en; const char* st; bool notch, diff, sim; int np; const PDef* par; const char* pre; };  // pre: строки «имя ТАБ id=знач;…»\n';
o += 'struct GenDef { const char* n; const char* cat; int np; const PDef* par; const char* pre; };\n';
const fx = [], skip = [];
d.fx.forEach((f, i) => {
  const viaEng = f.eng && !f.gl, key = viaEng ? '=' + f.k : f.k;
  if (!have.has(key)) { skip.push(f.k); return; }
  o += `static const PDef fxp${i}[] = {${f.par.map(par).join(',') || '{}'}};\n`;
  fx.push(`{${S(f.k)},${S(key)},${S(f.n)},${S(f.en)},${S(viaEng ? f.engSt : f.st)},${f.cat === 'notch'},${f.diff},${f.sim},${f.par.length},fxp${i},${S((f.pre || []).map(p => p[0] + '\t' + p[1]).join('\n'))}}`);
});
const gen = [];
d.gen.forEach((g, i) => { if (!g.eng || !have.has('g:' + g.n)) return; o += `static const PDef gp${i}[] = {${g.par.map(par).join(',') || '{}'}};\n`; gen.push(`{${S(g.n)},${S(g.cat)},${g.par.length},gp${i},${S((g.pre || []).map(p => p[0] + '\t' + p[1]).join('\n'))}}`); });
o += `static const FxDef kFx[] = {\n ${fx.join(',\n ')}};\nconstexpr int kFxN = ${fx.length};\n`;
o += `static const GenDef kGen[] = {\n ${gen.join(',\n ')}};\nconstexpr int kGenN = ${gen.length};\n}  // namespace m2\n`;
fs.writeFileSync(path.join(__dirname, '../src/fxmeta.hpp'), o);
console.log('эффектов', fx.length, 'генераторов', gen.length, 'пропущено', skip.join(','));
