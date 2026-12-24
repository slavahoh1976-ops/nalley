// Эталон композиции на процессоре: те же формулы, что в шейдерах WebGL (ffplayer.js FS_TEX и GPX в index.html)
// и в шейдерах Direct3D (core/d3dcomp.hpp). Распаковка BC — по спецификации Direct3D.
'use strict';
const q8 = (v) => Math.max(0, Math.min(255, Math.floor(v * 255 + 0.5)));
const cl = (v) => Math.max(0, Math.min(1, v));
function rgb565(c) { const r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31; return [(r << 3 | r >> 2) / 255, (g << 2 | g >> 4) / 255, (b << 3 | b >> 2) / 255]; }
function colorBlock(src, o, out, four, stride, x0, y0) {
  const c0 = src[o] | (src[o + 1] << 8), c1 = src[o + 2] | (src[o + 3] << 8), A = rgb565(c0), B = rgb565(c1);
  const pal = [[...A, 1], [...B, 1]];
  if (four || c0 > c1) { pal.push([0, 1, 2].map((k) => (2 * A[k] + B[k]) / 3).concat(1), [0, 1, 2].map((k) => (A[k] + 2 * B[k]) / 3).concat(1)); }
  else { pal.push([0, 1, 2].map((k) => (A[k] + B[k]) / 2).concat(1), [0, 0, 0, 0]); }
  const bits = (src[o + 4] | (src[o + 5] << 8) | (src[o + 6] << 16) | (src[o + 7] << 24)) >>> 0;
  for (let i = 0; i < 16; i++) { const p = pal[(bits >>> (2 * i)) & 3], k = ((y0 + (i >> 2)) * stride + x0 + (i & 3)) * 4; out[k] = p[0]; out[k + 1] = p[1]; out[k + 2] = p[2]; if (!four) out[k + 3] = p[3]; }
}
function alphaBlock(src, o, out, ch, stride, x0, y0) {
  const a0 = src[o], a1 = src[o + 1], v = [a0 / 255, a1 / 255];
  if (a0 > a1) for (let k = 1; k <= 6; k++) v.push(((7 - k) * a0 + k * a1) / 7 / 255); else { for (let k = 1; k <= 4; k++) v.push(((5 - k) * a0 + k * a1) / 5 / 255); v.push(0, 1); }
  let lo = (src[o + 2] | (src[o + 3] << 8) | (src[o + 4] << 16)) >>> 0, hi = (src[o + 5] | (src[o + 6] << 8) | (src[o + 7] << 16)) >>> 0;
  for (let i = 0; i < 16; i++) { const idx = i < 8 ? (lo >>> (3 * i)) & 7 : (hi >>> (3 * (i - 8))) & 7; out[((y0 + (i >> 2)) * stride + x0 + (i & 3)) * 4 + ch] = v[idx]; }
}
/** BC → RGBA float (как отдаёт видеокарта при выборке). kind: bc1 | bc3 | bc4 | bc5 */
function bc(kind, data, w, h) {
  const out = new Float32Array(w * h * 4), bw = w / 4, bs = kind === 'bc1' || kind === 'bc4' ? 8 : 16;
  for (let i = 0; i < out.length; i += 4) { out[i + 3] = 1; }
  for (let by = 0; by < h / 4; by++) for (let bx = 0; bx < bw; bx++) {
    const o = (by * bw + bx) * bs, x0 = bx * 4, y0 = by * 4;
    if (kind === 'bc1') colorBlock(data, o, out, false, w, x0, y0);
    else if (kind === 'bc3') { alphaBlock(data, o, out, 3, w, x0, y0); colorBlock(data, o + 8, out, true, w, x0, y0); }
    else if (kind === 'bc4') alphaBlock(data, o, out, 0, w, x0, y0);
    else { alphaBlock(data, o, out, 0, w, x0, y0); alphaBlock(data, o + 8, out, 1, w, x0, y0); }
  }
  return { px: out, w, h };
}
// билинейная выборка с обрезкой по краю (CLAMP), центры точек в (i+0.5)/w
function sample(T, u, v, f8) {
  const x = u * T.w - 0.5, y = v * T.h - 0.5, x0 = Math.floor(x), y0 = Math.floor(y), fx = x - x0, fy = y - y0, P = T.px;
  const at = (xx, yy, c) => { xx = Math.max(0, Math.min(T.w - 1, xx)); yy = Math.max(0, Math.min(T.h - 1, yy)); const v2 = P[(yy * T.w + xx) * 4 + c]; return f8 ? v2 / 255 : v2; };
  const r = [0, 0, 0, 0];
  for (let c = 0; c < 4; c++) r[c] = (at(x0, y0, c) * (1 - fx) + at(x0 + 1, y0, c) * fx) * (1 - fy) + (at(x0, y0 + 1, c) * (1 - fx) + at(x0 + 1, y0 + 1, c) * fx) * fy;
  return r;
}
/** Кадр клипа (как отдаёт texdec) → цвет слоя RGBA8, цвет умножен на альфу; vw×vh — размер клипа */
function decodeLayer(t, vw, vh) {
  const hq = t.fmt === 'ycg6' || t.fmt === 'yg10';
  const k0 = t.fmt === 'dxt1' ? 'bc1' : t.fmt === 'bc4' || t.fmt === 'ycg6' ? 'bc4' : t.fmt === 'yg10' ? 'bc5' : 'bc3';
  const T0 = bc(k0, t.data, t.tw, t.th), T1 = hq ? bc('bc5', t.chroma, t.cw, t.ch) : t.fmt === 'ycocg+a' ? bc('bc4', t.alpha, t.tw, t.th) : null;
  const mode = t.fmt === 'ycocg' ? 1 : t.fmt === 'ycocg+a' ? 2 : t.fmt === 'ycg6' ? 3 : t.fmt === 'yg10' ? 4 : 0;
  const sc = [vw / t.tw, vh / t.th], sc2 = hq ? [t.tw / 2 / t.cw, t.th / 2 / t.ch] : [1, 1], out = new Uint8Array(vw * vh * 4);
  for (let y = 0; y < vh; y++) for (let x = 0; x < vw; x++) {
    const qx = (x + 0.5) / vw * sc[0], qy = (y + 0.5) / vh * sc[1], c = sample(T0, qx, qy);
    let r;
    if (mode > 2.5) { const k = sample(T1, qx * sc2[0], qy * sc2[1]); const kx = k[0] - 0.50196078, ky = k[1] - 0.50196078, Y = c[0], a = mode > 3.5 ? c[1] : 1; r = [cl(Y + kx - ky) * a, cl(Y + ky) * a, cl(Y - kx - ky) * a, a]; }
    else if (mode < 0.5) { const a = t.fmt === 'dxt1' ? 1 : c[3]; r = t.premult ? [c[0], c[1], c[2], a] : [c[0] * a, c[1] * a, c[2] * a, a]; }
    else { const kx = c[0] - 0.50196078, ky = c[1] - 0.50196078, s = c[2] * 31.875 + 1, co = kx / s, cg = ky / s, Y = c[3]; const a = mode > 1.5 ? sample(T1, qx, qy)[0] : 1; r = [cl(Y + co - cg) * a, cl(Y + cg) * a, cl(Y - co - cg) * a, a]; }
    const k = (y * vw + x) * 4; for (let i = 0; i < 4; i++) out[k + i] = q8(r[i]);
  }
  return { px: out, w: vw, h: vh };
}
const BMS = { 'source-over': 0, multiply: 1, screen: 2, overlay: 3, difference: 4, lighter: 5 };
function bl(BM, cb, cs) {
  return cb.map((b, i) => { const s = cs[i]; if (BM === 1) return s * b; if (BM === 2) return s + b - s * b; if (BM === 3) return b >= 0.5 ? 1 - 2 * (1 - s) * (1 - b) : 2 * s * b; if (BM === 4) return Math.abs(b - s); return s; });
}
/** Композиция: layers [{img, inv:[a,b,c,d,e,f], q:[x,y,w,h], a, bm}] → RGBA8 (непрозрачный, с затемнением).
 *  Метки {op:'gb'} / {op:'ge', a, bm} — группа (свой прозрачный кадр, потом на кадр ниже); {op:'mb'} / {op:'me', m} — маска
 *  (1 альфа, 2 яркость, 3 яркость инверсия) — как в d3dcomp.hpp и composeLayers программы. */
function layerOn(A, W, H, L) {
  const B = new Uint8Array(W * H * 4), [a, b, c, d, e, f] = L.inv, Q = L.q, al = Math.min(1, L.a), BM = typeof L.bm === 'number' ? L.bm : (BMS[L.bm] ?? 0);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const k = (y * W + x) * 4, px = x + 0.5, py = y + 0.5, bb = [A[k] / 255, A[k + 1] / 255, A[k + 2] / 255, A[k + 3] / 255];
    const u = (a * px + c * py + e - Q[0]) / (Q[2] || 1), v = (b * px + d * py + f - Q[1]) / (Q[3] || 1);
    let s = [0, 0, 0, 0]; if (u >= 0 && v >= 0 && u <= 1 && v <= 1) s = sample(L.img, u, v, true).map((z) => z * al);
    let o;
    if (BM === 5) o = [Math.min(bb[0] + s[0], 1), Math.min(bb[1] + s[1], 1), Math.min(bb[2] + s[2], 1), Math.min(1, bb[3] + s[3])];
    else { const Cs = s[3] > 0 ? s.slice(0, 3).map((z) => z / s[3]) : [0, 0, 0], Cb = bb[3] > 0 ? bb.slice(0, 3).map((z) => z / bb[3]) : [0, 0, 0], X = bl(BM, Cb, Cs);
      o = [0, 1, 2].map((i) => (1 - bb[3]) * s[i] + (1 - s[3]) * bb[i] + s[3] * bb[3] * X[i]).concat(s[3] + bb[3] * (1 - s[3])); }
    for (let i = 0; i < 4; i++) B[k + i] = q8(o[i]);
  }
  return B;
}
function composite(W, H, layers, dark) {
  const root = new Uint8Array(W * H * 4); for (let i = 3; i < root.length; i += 4) root[i] = 255;
  const st = [root];
  for (const L of layers) {
    if (L.op === 'gb' || L.op === 'mb') { st.push(new Uint8Array(W * H * 4)); continue; }
    if (L.op === 'ge') { if (st.length < 2) continue; const g = st.pop(); st[st.length - 1] = layerOn(st[st.length - 1], W, H, { img: { px: g, w: W, h: H }, inv: [1, 0, 0, 1, 0, 0], q: [0, 0, W, H], a: L.a, bm: L.bm }); continue; }
    if (L.op === 'me') { if (st.length < 2) continue; const m = st.pop(), A = st[st.length - 1], B = new Uint8Array(W * H * 4);
      for (let i = 0; i < A.length; i += 4) { const ma = m[i + 3] / 255; let f = ma;
        if (L.m > 1.5) { const c = ma > 0 ? [m[i] / 255 / ma, m[i + 1] / 255 / ma, m[i + 2] / 255 / ma] : [0, 0, 0]; f = c[0] * 0.2125 + c[1] * 0.7154 + c[2] * 0.0721; if (L.m > 2.5) f = 1 - f; }
        f = cl(f); for (let c = 0; c < 4; c++) B[i + c] = q8(A[i + c] / 255 * f); }
      st[st.length - 1] = B; continue; }
    if (L.a <= 0.001) continue;
    st[st.length - 1] = layerOn(st[st.length - 1], W, H, L);
  }
  while (st.length > 1) { const g = st.pop(); st[st.length - 1] = layerOn(st[st.length - 1], W, H, { img: { px: g, w: W, h: H }, inv: [1, 0, 0, 1, 0, 0], q: [0, 0, W, H], a: 1, bm: 0 }); }
  const A = st[0], out = new Uint8Array(W * H * 4);
  for (let i = 0; i < out.length; i += 4) { out[i] = q8(A[i] / 255 * (1 - dark)); out[i + 1] = q8(A[i + 1] / 255 * (1 - dark)); out[i + 2] = q8(A[i + 2] / 255 * (1 - dark)); out[i + 3] = 255; }
  return out;
}
/** Матрица слоя: перенос в центр, сдвиг, поворот, масштаб (как layerMat) → обратная (a b c d e f) */
function layerInv(W, H, tx, ty, rotDeg, sx, sy) {
  const r = rotDeg * Math.PI / 180, cs = Math.cos(r), sn = Math.sin(r);
  // прямая: T(W/2+tx, H/2+ty) · R · S
  const a = cs * sx, b = sn * sx, c = -sn * sy, d = cs * sy, e = W / 2 + tx, f = H / 2 + ty, det = a * d - b * c;
  return [d / det, -b / det, -c / det, a / det, (c * f - d * e) / det, (b * e - a * f) / det];
}
/** сравнение двух RGBA8: сколько точек отличаются больше чем на tol, и наибольшее отличие */
function diff(x, y, tol) { let bad = 0, max = 0, n = x.length / 4; for (let i = 0; i < x.length; i += 4) { let m = 0; for (let c = 0; c < 3; c++) m = Math.max(m, Math.abs(x[i + c] - y[i + c])); max = Math.max(max, m); if (m > tol) bad++; } return { bad, share: +(bad / n * 100).toFixed(3), max }; }
module.exports = { bc, decodeLayer, composite, layerInv, diff, BMS };
