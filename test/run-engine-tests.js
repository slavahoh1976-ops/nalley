// Прогон движка на реальном ffmpeg: node test/run-engine-tests.js
'use strict';
const { execFileSync, spawnSync } = require('child_process');
const fs = require('fs');
const path = require('path');
const E = require('../src/engine/engine');

const T = path.join(require('os').tmpdir(), 'konverter-test');
fs.rmSync(T, { recursive: true, force: true });
fs.mkdirSync(T, { recursive: true });
const ff = (a) => execFileSync('ffmpeg', ['-hide_banner', '-loglevel', 'error', '-y', ...a]);

// исходники
const clip = path.join(T, 'clip.mp4');
ff(['-f', 'lavfi', '-i', 'testsrc2=s=1920x1080:r=25:d=10', '-f', 'lavfi', '-i', 'sine=f=440:d=10', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-shortest', clip]);
const odd = path.join(T, 'odd.mov');
ff(['-f', 'lavfi', '-i', 'testsrc=s=1278x718:r=30:d=4', '-c:v', 'prores_ks', odd]);
const imgs = [];
const sizes = ['800x600', '600x900', '1920x1080', '500x500'];
sizes.forEach((sz, i) => {
  const p = path.join(T, `img ${i} 'кадр'.png`);
  ff(['-f', 'lavfi', '-i', `color=c=${['red', 'green', 'blue', 'yellow'][i]}@0.6:s=${sz},format=rgba,geq=r='r(X,Y)':g='g(X,Y)':b='b(X,Y)':a='if(lt(hypot(X-W/2,Y-H/2),min(W,H)/2.2),255,60)'`, '-frames:v', '1', p]);
  imgs.push(p);
});

function probe(file) {
  const j = JSON.parse(execFileSync('ffprobe', ['-v', 'error', '-show_streams', '-show_format', '-of', 'json', file]).toString());
  const v = j.streams.find((s) => s.codec_type === 'video');
  const a = j.streams.find((s) => s.codec_type === 'audio');
  return { codec: v.codec_name, tag: v.codec_tag_string, pix: v.pix_fmt, w: v.width, h: v.height, dur: +(+j.format.duration).toFixed(2), audio: a ? a.codec_name : '-' };
}
const info = { duration: 10, width: 1920, height: 1080, fps: 25, hasAudio: true };
const caps = { hw: {} };
let fails = 0;
function run(name, built, out, expect) {
  const isSeq = out.includes('%');
  const r = spawnSync('ffmpeg', built.args.map((x) => x.replace('{{tmp:sequence.ffconcat}}', path.join(T, 'sequence.ffconcat'))), { encoding: 'utf8' });
  if (r.status !== 0) { fails++; console.log(`✗ ${name}\n   ${r.stderr.split('\n').slice(-6).join('\n   ')}\n   ARGS: ${built.args.join(' ')}`); return; }
  if (isSeq) { console.log(`✓ ${name} (кадры записаны)`); return; }
  let p;
  try { p = probe(out); } catch (e) { fails++; console.log(`✗ ${name}: ffprobe не читает результат`); return; }
  const bad = Object.entries(expect || {}).filter(([k, v]) => (k === 'dur' ? Math.abs(p.dur - v) > 0.15 : p[k] !== v));
  if (bad.length) fails++;
  const mb = (fs.statSync(out).size / 1e6).toFixed(1);
  console.log(`${bad.length ? '✗' : '✓'} ${name.padEnd(44)} ${p.codec}/${p.tag} ${p.pix} ${p.w}x${p.h} ${p.dur}s audio:${p.audio} ${mb}MB ${bad.length ? 'ОЖИДАЛОСЬ ' + JSON.stringify(Object.fromEntries(bad)) : ''}${built.warnings.length ? '  ⚠ ' + built.warnings.join(' ') : ''}`);
}
function conv(name, settings, trim, expect, input = clip, inf = info) {
  const ext = E.outputExt(settings);
  const out = path.join(T, name.replace(/[^\w]+/g, '_') + (ext === 'png' ? '_%05d.png' : '.' + ext));
  let b;
  try { b = E.buildConvert({ input, info: inf, trim, settings, output: out }, caps); } catch (e) { console.log(`• ${name}: ${e.message}`); return; }
  if (ext === 'png') { run(name, b, out, null); const n = fs.readdirSync(T).filter((f) => f.startsWith(name.replace(/[^\w]+/g, '_'))).length; console.log(`   кадров PNG: ${n}`); return; }
  run(name, b, out, Object.assign({ dur: +b.duration.toFixed(2) }, expect));
}

const SKIP = process.argv.includes('--skip-codecs');
if (!SKIP) {
console.log('── Кодеки');
conv('HAP', { codec: 'hap', variant: 'hap' }, null, { codec: 'hap', tag: 'Hap1', audio: 'pcm_s16le' });
conv('HAP Alpha', { codec: 'hap', variant: 'hap_alpha' }, null, { tag: 'Hap5' });
conv('HAP Q', { codec: 'hap', variant: 'hap_q' }, null, { tag: 'HapY' });
conv('ProRes Proxy', { codec: 'prores', variant: '0' }, null, { tag: 'apco' });
conv('ProRes LT', { codec: 'prores', variant: '1' }, null, { tag: 'apcs' });
conv('ProRes 422', { codec: 'prores', variant: '2' }, null, { tag: 'apcn' });
conv('ProRes HQ', { codec: 'prores', variant: '3' }, null, { tag: 'apch' });
conv('ProRes 4444', { codec: 'prores', variant: '4' }, null, { tag: 'ap4h', pix: 'yuv444p12le' });
conv('ProRes 4444 Alpha', { codec: 'prores', variant: '4a' }, null, { tag: 'ap4h', pix: 'yuva444p12le' });
conv('ProRes 4444 XQ Alpha', { codec: 'prores', variant: '5a' }, null, { tag: 'ap4x', pix: 'yuva444p12le' });
conv('H264 high', { codec: 'h264', variant: 'high', quality: 'high' }, null, { codec: 'h264', audio: 'aac' });
conv('H264 baseline bitrate', { codec: 'h264', variant: 'baseline', quality: 'bitrate', bitrate: 6 }, null, { codec: 'h264' });
conv('H264 mov', { codec: 'h264', variant: 'main', container: 'mov' }, null, { codec: 'h264' });
conv('HEVC main', { codec: 'hevc', variant: 'main', speed: 'veryfast' }, null, { codec: 'hevc', tag: 'hvc1' });
conv('HEVC main10', { codec: 'hevc', variant: 'main10', speed: 'veryfast' }, null, { pix: 'yuv420p10le' });
conv('VP9', { codec: 'vp9', variant: 'yuv', speed: 'veryfast' }, null, { codec: 'vp9', audio: 'opus' });
conv('VP9 alpha', { codec: 'vp9', variant: 'alpha', speed: 'veryfast' }, null, { codec: 'vp9' });
conv('AV1', { codec: 'av1', variant: '8', speed: 'veryfast' }, null, { codec: 'av1' });
conv('QT Animation alpha', { codec: 'qtrle', variant: 'rgba', size: { mode: 'percent', percent: 25 } }, null, { codec: 'qtrle', pix: 'argb', w: 480, h: 270 });
conv('GIF', { codec: 'gif', variant: 'std', fps: 10, size: { mode: 'custom', w: 320, h: 0, fit: 'fit' } }, { in: 0, out: 2 }, { codec: 'gif', w: 320, h: 180 });
conv('PNG seq', { codec: 'png', variant: 'rgba', fps: 5, size: { mode: 'percent', percent: 10 } }, { in: 1, out: 2 });
conv('DXV (блок)', { codec: 'dxv', variant: 'nqa' }, null);
}

console.log('── Обрезка');
conv('Trim start+end', { codec: 'h264', speed: 'veryfast' }, { in: 2, out: 7.5 }, { dur: 5.5 });
conv('Cut middle x2', { codec: 'h264', speed: 'veryfast' }, { in: 1, out: 9, cuts: [{ start: 3, end: 4 }, { start: 6, end: 6.5 }, { start: 3.5, end: 4.2 }] }, { dur: 6.3, audio: 'aac' });
conv('Cut middle HAP', { codec: 'hap', variant: 'hap' }, { cuts: [{ start: 0, end: 2 }, { start: 5, end: 8 }] }, { dur: 5 });
console.log('   keptRanges:', JSON.stringify(E.keptRanges(10, { in: 1, out: 9, cuts: [{ start: 3, end: 4 }, { start: 6, end: 6.5 }, { start: 3.5, end: 4.2 }] })));

console.log('── Размер / кадр / эффекты');
conv('Resize fit 1080x1920', { codec: 'h264', speed: 'veryfast', size: { mode: 'preset', preset: '1080x1920', fit: 'fit' } }, null, { w: 1080, h: 1920 });
conv('Resize fill square', { codec: 'h264', speed: 'veryfast', size: { mode: 'preset', preset: '1080x1080', fit: 'fill' } }, null, { w: 1080, h: 1080 });
conv('Resize stretch neighbor', { codec: 'hap', size: { mode: 'custom', w: 500, h: 300, fit: 'stretch', scaler: 'neighbor' } }, null, { w: 500, h: 300 });
conv('Odd size -> HAP align4', { codec: 'hap', variant: 'hap' }, null, { w: 1280, h: 720 }, odd, { duration: 4, width: 1278, height: 718, fps: 30 });
conv('Odd size -> H264 even', { codec: 'h264', speed: 'veryfast' }, null, { w: 1278, h: 718 }, odd, { duration: 4, width: 1278, height: 718, fps: 30 });
conv('Crop+rotate90+flip', { codec: 'h264', speed: 'veryfast', cropOn: true, crop: { l: 100, r: 100, t: 40, b: 40 }, rotate: 90, flipH: true }, null, { w: 1000, h: 1720 });
conv('Speed x2 + fps 50 + fades', { codec: 'h264', speed: 'veryfast', playSpeed: 2, fps: 50, fadeIn: 1, fadeOut: 1 }, null, { dur: 5 });
conv('Slow x0.25', { codec: 'h264', speed: 'veryfast', playSpeed: 0.25 }, { in: 0, out: 2 }, { dur: 8 });
conv('Reverse', { codec: 'h264', speed: 'veryfast', reverse: true }, { in: 0, out: 3 }, { dur: 3 });
conv('Audio off', { codec: 'h264', speed: 'veryfast', audio: { enabled: false } }, { in: 0, out: 2 }, { audio: '-' });
conv('Audio 24bit 48k mono', { codec: 'prores', variant: '0', audio: { bitDepth: 24, sampleRate: 48000, channels: 1 } }, { in: 0, out: 2 }, { audio: 'pcm_s24le' });

console.log('── Из картинок');
function slide(name, slideOpts, settings, expect) {
  const ext = E.outputExt(settings);
  const out = path.join(T, 'slides_' + name.replace(/[^\w]+/g, '_') + '.' + ext);
  const images = slideOpts.images || imgs.map((p) => ({ path: p }));
  const b = E.buildSlideshow({ images, slide: slideOpts, settings, output: out }, caps);
  for (const f of b.files) fs.writeFileSync(path.join(T, f.name), f.content);
  run('slides: ' + name, b, out, Object.assign({ dur: +b.duration.toFixed(2) }, expect));
}
slide('fade 3s/1s 1080p', { duration: 3, transition: { enabled: true, type: 'fade', duration: 1 } }, { codec: 'h264', speed: 'veryfast' }, { w: 1920, h: 1080, dur: 9 });
slide('no transition', { duration: 2, transition: { enabled: false } }, { codec: 'h264', speed: 'veryfast' }, { dur: 8 });
slide('per-image duration', { duration: 2, images: imgs.map((p, i) => ({ path: p, duration: i === 0 ? 5 : 0 })), transition: { enabled: true, type: 'slideleft', duration: 0.5 } }, { codec: 'h264', speed: 'veryfast' }, { dur: 9.5 });
slide('alpha ProRes transparent', { duration: 2, bg: 'transparent', transition: { enabled: true, type: 'dissolve', duration: 0.5 }, w: 1280, h: 720 }, { codec: 'prores', variant: '4a' }, { pix: 'yuva444p12le', w: 1280, h: 720 });
slide('HAP Alpha fill', { duration: 1, fit: 'fill', bg: 'transparent', w: 1000, h: 1000, transition: { enabled: true, type: 'circleopen', duration: 0.4 } }, { codec: 'hap', variant: 'hap_alpha' }, { tag: 'Hap5' });
slide('white bg + fades', { duration: 2, bg: '#ffffff', fadeIn: 1, fadeOut: 1, transition: { enabled: true, type: 'wipeleft', duration: 0.5 } }, { codec: 'h264', speed: 'veryfast' }, {});
slide('sequence 25fps', { mode: 'sequence', fps: 25, images: Array.from({ length: 50 }, (_, i) => ({ path: imgs[i % 4] })) }, { codec: 'h264', speed: 'veryfast' }, { dur: 2 });
console.log('── Склейка');
{
  const clips = [
    { input: clip, info, trim: { in: 1, out: 4 } },
    { input: odd, info: { duration: 4, width: 1278, height: 718, fps: 30, hasAudio: false }, trim: null },
    { input: clip, info, trim: { in: 0, out: 6, cuts: [{ start: 2, end: 4 }] } },
  ];
  for (const [nm, tr, set, exp] of [
    ['merge concat', { enabled: false }, { codec: 'h264', speed: 'veryfast' }, { dur: 11, w: 1920, h: 1080, audio: 'aac' }],
    ['merge xfade', { enabled: true, type: 'fade', duration: 1 }, { codec: 'h264', speed: 'veryfast' }, { dur: 9 }],
    ['merge HAP alpha 720p', { enabled: true, type: 'wipeleft', duration: 0.5 }, { codec: 'hap', variant: 'hap_alpha' }, { w: 1280, h: 720, tag: 'Hap5' }],
  ]) {
    const ext = E.outputExt(set);
    const out = path.join(T, nm.replace(/\W+/g, '_') + '.' + ext);
    const b = E.buildMerge({ clips, merge: { transition: tr, bg: 'transparent', w: nm.includes('720') ? 1280 : 0, h: nm.includes('720') ? 720 : 0 }, settings: set, output: out }, caps);
    run(nm, b, out, Object.assign({ dur: +b.duration.toFixed(2) }, exp));
  }
  const px = path.join(T, 'proxy.mp4');
  const r = spawnSync('ffmpeg', E.buildProxy(clip, px), { encoding: 'utf8' });
  console.log(r.status === 0 && fs.existsSync(px) ? '✓ прокси из HAP для плеера' : '✗ прокси: ' + r.stderr.slice(-300));
}
const music = path.join(T, 'music.wav');
ff(['-f', 'lavfi', '-i', 'sine=f=330:d=3', music]);
slide('music loop + fade', { duration: 2, audio: { path: music, loop: true, fadeOut: 1 }, transition: { enabled: true, type: 'fade', duration: 0.5 } }, { codec: 'h264', speed: 'veryfast' }, { audio: 'aac', dur: 6.5 });
slide('one image', { duration: 3, images: [{ path: imgs[0] }] }, { codec: 'hap', variant: 'hap_q' }, { dur: 3 });
for (const [t] of E.TRANSITIONS) {
  const out = path.join(T, `tr_${t}.mp4`);
  const b = E.buildSlideshow({ images: imgs.slice(0, 2).map((p) => ({ path: p })), slide: { duration: 1, w: 320, h: 180, transition: { enabled: true, type: t, duration: 0.5 } }, settings: { codec: 'h264', speed: 'veryfast' }, output: out });
  const r = spawnSync('ffmpeg', b.args, { encoding: 'utf8' });
  if (r.status !== 0) { fails++; console.log('✗ переход', t, r.stderr.split('\n').slice(-3).join(' ')); }
}
console.log(`   переходов проверено: ${E.TRANSITIONS.length}`);
console.log(fails ? `\nОШИБОК: ${fails}` : '\nВСЁ ПРОШЛО');
process.exit(fails ? 1 : 0);
