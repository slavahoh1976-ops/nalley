// NAlley — DXV 3 с альфой (Normal Quality, With Alpha) своими силами.
// ffmpeg кодирует только DXV без альфы. Текстуру DXT5 с альфой он умеет делать для HAP Alpha:
// берём такой ролик (без второго сжатия) и перекладываем каждый кадр в контейнер DXV 3
// («5TXD», версия 3, флаг «текстура без сжатия»), меняем код кодека в MOV на DXD3.
// Звук и остальные дорожки переносятся как есть. Размер кадра на выходе — исходный (без полей).
'use strict';
const fs = require('fs');

// ── чтение атомов MOV
function readAtoms(buf, start, end) {
  const out = [];
  let p = start;
  while (p + 8 <= end) {
    let size = buf.readUInt32BE(p);
    const type = buf.toString('latin1', p + 4, p + 8);
    let hdr = 8;
    if (size === 1) { size = Number(buf.readBigUInt64BE(p + 8)); hdr = 16; } else if (size === 0) size = end - p;
    if (size < hdr || p + size > end) break;
    out.push({ type, start: p, hdr, end: p + size });
    p += size;
  }
  return out;
}
const CONT = new Set(['moov', 'trak', 'mdia', 'minf', 'stbl', 'edts', 'dinf', 'udta']);
function box(type, ...parts) {
  const body = Buffer.concat(parts);
  const h = Buffer.alloc(8); h.writeUInt32BE(body.length + 8, 0); h.write(type, 4, 'latin1');
  return Buffer.concat([h, body]);
}

// таблицы дорожки → смещение и размер каждого кадра в файле
function sampleTable(buf, stbl) {
  const kids = readAtoms(buf, stbl.start + stbl.hdr, stbl.end);
  const get = (t) => kids.find((k) => k.type === t);
  const stsz = get('stsz'), stsc = get('stsc'), stco = get('stco') || get('co64');
  let p = stsz.start + stsz.hdr + 4;
  const fixed = buf.readUInt32BE(p), count = buf.readUInt32BE(p + 4); p += 8;
  const sizes = [];
  for (let i = 0; i < count; i++) sizes.push(fixed || buf.readUInt32BE(p + i * 4));
  p = stsc.start + stsc.hdr + 4;
  const nsc = buf.readUInt32BE(p); p += 4;
  const sc = [];
  for (let i = 0; i < nsc; i++) sc.push([buf.readUInt32BE(p + i * 12), buf.readUInt32BE(p + i * 12 + 4)]);
  p = stco.start + stco.hdr + 4;
  const nco = buf.readUInt32BE(p); p += 4;
  const co = [];
  for (let i = 0; i < nco; i++) co.push(stco.type === 'co64' ? Number(buf.readBigUInt64BE(p + i * 8)) : buf.readUInt32BE(p + i * 4));
  const offs = [];
  let s = 0;
  for (let c = 0; c < co.length; c++) {
    let per = sc[0][1];
    for (const [first, n] of sc) if (c + 1 >= first) per = n;
    let o = co[c];
    for (let k = 0; k < per && s < sizes.length; k++, s++) { offs.push(o); o += sizes[s]; }
  }
  return { sizes, offs };
}

// кадр HAP Alpha (DXT5, без второго сжатия) → кадр DXV 3 DXT5 «без сжатия»
function hapFrameToDxv(fr, show) {
  let size = fr[0] | (fr[1] << 8) | (fr[2] << 16), type = fr[3], hdr = 4;
  if (size === 0) { size = fr.readUInt32LE(4); hdr = 8; }
  if (type !== 0xae) throw new Error(`неожиданный кадр HAP (тип 0x${type.toString(16)})`);
  let tex = fr.subarray(hdr, hdr + size);
  // декодер DXV считает ширину текстуры кратной 16 пикселям: дописываем справа прозрачные блоки DXT5
  if (show && show.w) {
    const bw = Math.ceil(show.w / 4), bw16 = Math.ceil(show.w / 16) * 4, rows = tex.length / (bw * 16);
    if (bw16 !== bw && Number.isInteger(rows)) {
      const out = Buffer.alloc(rows * bw16 * 16);
      for (let r = 0; r < rows; r++) tex.copy(out, r * bw16 * 16, r * bw * 16, (r + 1) * bw * 16);
      tex = out;
    }
  }
  const h = Buffer.alloc(12);
  h.write('5TXD', 0, 'latin1'); // метка DXT5 (DXV хранит её наоборот)
  h[4] = 4; h[5] = 0; // версия 3.0 (хранится как «старшая + 1»)
  h[6] = 1; // текстура без сжатия
  h[7] = 0;
  h.writeUInt32LE(tex.length, 8);
  return Buffer.concat([h, tex]);
}

/**
 * src: MOV с HAP Alpha (compressor none, chunks 1), dst: MOV с DXV 3 (DXD3).
 * show: { w, h } — размер кадра; текстура дополняется прозрачными блоками до ширины, кратной 16.
 */
function topAtoms(fd, fileSize) {
  const out = [], h = Buffer.alloc(16);
  let p = 0;
  while (p + 8 <= fileSize) {
    fs.readSync(fd, h, 0, 16, p);
    let size = h.readUInt32BE(0), hdr = 8;
    const type = h.toString('latin1', 4, 8);
    if (size === 1) { size = Number(h.readBigUInt64BE(8)); hdr = 16; } else if (size === 0) size = fileSize - p;
    if (size < hdr) break;
    out.push({ type, start: p, hdr, end: p + size });
    p += size;
  }
  return out;
}
function hapAlphaToDxv(src, dst, show) {
  const sfd = fs.openSync(src, 'r');
  try { return convert(sfd, fs.fstatSync(sfd).size, dst, show); } finally { fs.closeSync(sfd); }
}
function convert(sfd, fileSize, dst, show) {
  const top = topAtoms(sfd, fileSize);
  const m = top.find((a) => a.type === 'moov');
  const f = top.find((a) => a.type === 'ftyp');
  if (!m) throw new Error('в промежуточном файле нет moov');
  // в памяти держим только moov (и ftyp); кадры читаем с диска по одному
  const buf = Buffer.alloc(m.end - m.start);
  fs.readSync(sfd, buf, 0, buf.length, m.start);
  const moov = { type: 'moov', start: 0, hdr: m.hdr, end: buf.length };
  const ftypBuf = f ? (() => { const b = Buffer.alloc(f.end - f.start); fs.readSync(sfd, b, 0, b.length, f.start); return b; })() : null;
  // все кадры всех дорожек — в порядке их расположения в файле
  const tracks = [];
  for (const t of readAtoms(buf, moov.start + moov.hdr, moov.end).filter((a) => a.type === 'trak')) {
    let stbl = null, stsd = null, video = false;
    const walk = (a) => {
      for (const k of readAtoms(buf, a.start + a.hdr, a.end)) {
        if (k.type === 'stbl') stbl = k;
        if (k.type === 'stsd') stsd = k;
        if (k.type === 'hdlr' && buf.toString('latin1', k.start + k.hdr + 8, k.start + k.hdr + 12) === 'vide') video = true;
        if (CONT.has(k.type)) walk(k);
      }
    };
    walk(t);
    if (!stbl) continue;
    if (video && stsd) {
      const fmt = buf.toString('latin1', stsd.start + stsd.hdr + 12, stsd.start + stsd.hdr + 16);
      if (fmt !== 'Hap5') video = false;
    }
    tracks.push({ trak: t, stbl, stsd, video, ...sampleTable(buf, stbl) });
  }
  const all = [];
  for (const tr of tracks) tr.sizes.forEach((sz, i) => all.push({ tr, i, off: tr.offs[i], sz }));
  all.sort((a, b) => a.off - b.off);

  const fd = fs.openSync(dst, 'w');
  try {
    let pos = 0;
    const write = (b) => { fs.writeSync(fd, b, 0, b.length, pos); pos += b.length; };
    write(ftypBuf || box('ftyp', Buffer.from('qt  \0\0\x02\0qt  ', 'latin1')));
    // mdat с 64-битным размером: файл может быть больше 4 ГБ
    const mdatStart = pos;
    const mh = Buffer.alloc(16); mh.writeUInt32BE(1, 0); mh.write('mdat', 4, 'latin1');
    write(mh);
    for (const tr of tracks) { tr.newOffs = new Array(tr.sizes.length); tr.newSizes = tr.sizes.slice(); }
    for (const s of all) {
      let data = Buffer.alloc(s.sz); fs.readSync(sfd, data, 0, s.sz, s.off);
      if (s.tr.video) data = hapFrameToDxv(data, show);
      s.tr.newOffs[s.i] = pos; s.tr.newSizes[s.i] = data.length;
      write(data);
    }
    mh.writeBigUInt64BE(BigInt(pos - mdatStart), 8);
    fs.writeSync(fd, mh, 0, 16, mdatStart);
    write(rebuildMoov(buf, moov, tracks, show));
  } finally { fs.closeSync(fd); }
}

// новый moov: в каждой дорожке «один кадр — один кусок», адреса 64-битные; у видео — DXD3 и настоящий размер
function rebuildMoov(buf, moov, tracks, show) {
  const rebuild = (a, tr) => {
    if (a.type === 'stbl' && tr) {
      const parts = [];
      for (const k of readAtoms(buf, a.start + a.hdr, a.end)) {
        if (k.type === 'stsz') {
          const b = Buffer.alloc(12 + tr.newSizes.length * 4);
          b.writeUInt32BE(0, 4); b.writeUInt32BE(tr.newSizes.length, 8);
          tr.newSizes.forEach((v, i) => b.writeUInt32BE(v, 12 + i * 4));
          parts.push(box('stsz', b));
        } else if (k.type === 'stsc') {
          const b = Buffer.alloc(20); b.writeUInt32BE(1, 4); b.writeUInt32BE(1, 8); b.writeUInt32BE(1, 12); b.writeUInt32BE(1, 16);
          parts.push(box('stsc', b));
        } else if (k.type === 'stco' || k.type === 'co64') {
          const b = Buffer.alloc(8 + tr.newOffs.length * 8);
          b.writeUInt32BE(tr.newOffs.length, 4);
          tr.newOffs.forEach((v, i) => b.writeBigUInt64BE(BigInt(v), 8 + i * 8));
          parts.push(box('co64', b));
        } else if (k.type === 'stsd' && tr.video) {
          const b = Buffer.from(buf.subarray(k.start + k.hdr, k.end));
          // запись описания: [8 версия/число][4 размер][4 код]… ширина/высота на 32+8, имя компрессора на 50+8
          b.write('DXD3', 12, 'latin1');
          if (show && show.w) { b.writeUInt16BE(show.w, 8 + 32); b.writeUInt16BE(show.h, 8 + 34); }
          const name = 'Resolume DXV'; b.fill(0, 8 + 50, 8 + 82); b[8 + 50] = name.length; b.write(name, 8 + 51, 'latin1');
          parts.push(box('stsd', b));
        } else parts.push(buf.subarray(k.start, k.end));
      }
      return box('stbl', ...parts);
    }
    if (a.type === 'tkhd' && tr && tr.video && show && show.w) {
      const b = Buffer.from(buf.subarray(a.start, a.end));
      const v = b[a.hdr]; const o = a.hdr + (v === 1 ? 88 : 76);
      b.writeUInt32BE(show.w * 65536, o); b.writeUInt32BE(show.h * 65536, o + 4);
      return b;
    }
    if (CONT.has(a.type) || a.type === 'trak') {
      const t = a.type === 'trak' ? tracks.find((x) => x.trak.start === a.start) : tr;
      return box(a.type, ...readAtoms(buf, a.start + a.hdr, a.end).map((k) => rebuild(k, t)));
    }
    return buf.subarray(a.start, a.end);
  };
  return rebuild(moov, null);
}

module.exports = { hapAlphaToDxv, hapFrameToDxv };
