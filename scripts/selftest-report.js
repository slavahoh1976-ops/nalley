// Отчёт самопроверки для GitHub Actions: node scripts/selftest-report.js <папка> <имя сборки>
'use strict';
const fs = require('fs'), path = require('path');
const dir = process.argv[2], label = process.argv[3] || '';
let r;
try { r = JSON.parse(fs.readFileSync(path.join(dir, 'selftest.json'), 'utf8')); }
catch (e) { console.log(`::error::${label}: самопроверка не дала отчёта — программа не запустилась или зависла`); process.exit(1); }
const esc = (s) => String(s).replace(/%/g, '%25').replace(/\r/g, '').replace(/\n/g, '%0A');
const lines = r.checks.map((c) => `${c.ok ? '✓' : c.important ? '✗' : '⚠'} ${c.name}${c.info ? ' — ' + c.info : ''}`);
console.log(lines.join('\n'));
console.log(`::notice title=Самопроверка ${label} (${r.platform}, Electron ${r.electron}, NAlley ${r.version})::${esc(lines.join('\n'))}`);
r.checks.filter((c) => !c.ok).slice(0, 9).forEach((c) => console.log(`::${c.important ? 'error' : 'warning'}::${label}: ${esc(c.name + (c.info ? ' — ' + c.info : ''))}`));
process.exit(r.ok ? 0 : 1);
