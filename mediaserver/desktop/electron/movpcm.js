// Звук PCM из MOV/MP4 (DXV/HAP из Resolume Alley и т.п.) — прямо из файла, только звуковые куски, без ffmpeg.
// Возвращает true, если WAV записан; false — дорожка не PCM (тогда пусть вынимает ffmpeg).
'use strict';
const fs = require('fs');

function atoms(fd, start, end, out, want, depth) {
  const h = Buffer.alloc(16);
  let p = start;
  while (p + 8 <= end) {
    fs.readSync(fd, h, 0, 16, p);
    let size = h.readUInt32BE(0), hdr = 8;
    const type = h.toString('latin1', 4, 8);
    if (size === 1) { size = Number(h.readBigUInt64BE(8)); hdr = 16; } else if (size === 0) size = end - p;
    if (size < hdr || p + size > end) break;
    out.push({ type, start: p, hdr, end: p + size, depth });
    if (want.has(type)) atoms(fd, p + hdr, p + size, out, want, depth + 1);
    p += size;
  }
  return out;
}
const rd = (fd, a) => { const b = Buffer.alloc(a.end - a.start - a.hdr); fs.readSync(fd, b, 0, b.length, a.start + a.hdr); return b; };

function pcmToWav(src, dst) {
  const fd = fs.openSync(src, 'r');
  try {
    const size = fs.fstatSync(fd).size;
    const top = atoms(fd, 0, size, [], new Set(), 0), moov = top.find((a) => a.type === 'moov');
    if (!moov) return false;
    const traks = atoms(fd, moov.start + moov.hdr, moov.end, [], new Set(), 0).filter((a) => a.type === 'trak');
    for (const t of traks) {
      const all = atoms(fd, t.start + t.hdr, t.end, [], new Set(['mdia', 'minf', 'stbl']), 0);
      const hdlr = all.find((a) => a.type === 'hdlr'); if (!hdlr || rd(fd, hdlr).toString('latin1', 8, 12) !== 'soun') continue;
      const stsd = rd(fd, all.find((a) => a.type === 'stsd'));
      const fmt = stsd.toString('latin1', 12, 16), ver = stsd.readUInt16BE(24);
      let ch = stsd.readUInt16BE(32), bits = stsd.readUInt16BE(34), rate = stsd.readUInt32BE(40) / 65536, le = fmt === 'sowt';
      if (ver === 2) { rate = stsd.readDoubleBE(48); ch = stsd.readUInt32BE(56); bits = stsd.readUInt32BE(64); const fl = stsd.readUInt32BE(68); if (fmt === 'lpcm') le = !(fl & 2); if (fl & 1) return false; }
      if (!['sowt', 'twos', 'lpcm', 'in24'].includes(fmt) || ![16, 24].includes(bits) || ch < 1 || ch > 8 || !(rate > 1000)) return false;
      if (fmt === 'in24') { bits = 24; le = stsd.includes(Buffer.from('enda')) && (() => { const k = stsd.indexOf(Buffer.from('enda')); return stsd.readUInt16BE(k + 4) === 1; })(); }  // «enda» = 1 — младший байт первым
      const bpf = ch * bits / 8;
      const st = (n) => { const a = all.find((x) => x.type === n); return a ? rd(fd, a) : null; };
      const stco = st('stco'), co64 = st('co64'), stsc = st('stsc');
      if ((!stco && !co64) || !stsc) return false;
      const nCh = (stco || co64).readUInt32BE(4), offs = [];
      for (let i = 0; i < nCh; i++) offs.push(stco ? stco.readUInt32BE(8 + i * 4) : Number(co64.readBigUInt64BE(8 + i * 8)));
      // сэмплов в куске (для PCM один «сэмпл» = один кадр звука)
      const ns = stsc.readUInt32BE(4), per = new Array(nCh).fill(0);
      for (let i = 0; i < ns; i++) {
        const first = stsc.readUInt32BE(8 + i * 12) - 1, spc = stsc.readUInt32BE(12 + i * 12), next = i + 1 < ns ? stsc.readUInt32BE(8 + (i + 1) * 12) - 1 : nCh;
        for (let c = first; c < next && c < nCh; c++) per[c] = spc;
      }
      // v1: samplesPerPacket/bytesPerFrame — если в куске указаны пакеты, а не кадры
      let mul = 1; if (ver === 1) { const spp = stsd.readUInt32BE(48), bpfr = stsd.readUInt32BE(56); if (spp > 1 && bpfr) mul = 1; }
      const total = per.reduce((a, b) => a + b * bpf * mul, 0);
      if (!total || total > 2e9) return false;
      const out = fs.openSync(dst, 'w');
      try {
        const hdr = Buffer.alloc(44), ob = 16;  // всегда 16 бит на выходе
        const frames = total / bpf, dataLen = frames * ch * 2;
        hdr.write('RIFF', 0); hdr.writeUInt32LE(36 + dataLen, 4); hdr.write('WAVE', 8); hdr.write('fmt ', 12); hdr.writeUInt32LE(16, 16);
        hdr.writeUInt16LE(1, 20); hdr.writeUInt16LE(ch, 22); hdr.writeUInt32LE(Math.round(rate), 24); hdr.writeUInt32LE(Math.round(rate) * ch * 2, 28);
        hdr.writeUInt16LE(ch * 2, 32); hdr.writeUInt16LE(ob, 34); hdr.write('data', 36); hdr.writeUInt32LE(dataLen, 40);
        fs.writeSync(out, hdr);
        for (let i = 0; i < nCh; i++) {
          const n = per[i] * bpf * mul; if (!n) continue;
          const b = Buffer.alloc(n); fs.readSync(fd, b, 0, n, offs[i]);
          let o;
          if (bits === 16 && le) o = b;
          else if (bits === 16) { o = Buffer.alloc(n); for (let k = 0; k < n; k += 2) { o[k] = b[k + 1]; o[k + 1] = b[k]; } }
          else { o = Buffer.alloc(n / 3 * 2); for (let k = 0, j = 0; k < n; k += 3, j += 2) { if (le) { o[j] = b[k + 1]; o[j + 1] = b[k + 2]; } else { o[j] = b[k + 1]; o[j + 1] = b[k]; } } }
          fs.writeSync(out, o);
        }
      } finally { fs.closeSync(out); }
      return true;
    }
    return false;
  } finally { fs.closeSync(fd); }
}
module.exports = { pcmToWav };
