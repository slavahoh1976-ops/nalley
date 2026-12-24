// Сцены экранов для сверки движка C++ с renderScreen программы
'use strict';
const sl = (o) => Object.assign({ on: true, src: 'comp', name: 'Слайс', in: { cx: 160, cy: 90, w: 320, h: 180, rot: 0 }, out: { cx: 200, cy: 120, w: 400, h: 240, rot: 0 },
  pts: null, flip: 'none', soft: { on: false, l: 0, r: 0, t: 0, b: 0, gm: 1 }, bbg: false, br: 0, ct: 0, r: 0, g: 0, b: 0 }, o);
const scr = (o) => Object.assign({ id: 1, name: 'Экран', w: 400, h: 240, on: true, op: 1, br: 0, ct: 0, r: 0, g: 0, b: 0, slices: [], masks: [] }, o);
const mk = (o) => Object.assign({ on: true, mode: 'keep', shape: 'rect', cx: 200, cy: 120, w: 200, h: 120, rot: 0 }, o);
module.exports = [
  ['два слайса, масштаб и цвет', scr({ slices: [sl({ in: { cx: 80, cy: 90, w: 160, h: 180, rot: 0 }, out: { cx: 100, cy: 120, w: 200, h: 240, rot: 0 }, br: 20, ct: 10 }),
    sl({ in: { cx: 240, cy: 90, w: 160, h: 180, rot: 0 }, out: { cx: 300, cy: 100, w: 180, h: 160, rot: 0 }, r: -30, b: 20 })] })],
  ['поворот выхода, подложка, прозрачность экрана', scr({ op: 0.7, slices: [sl({ out: { cx: 200, cy: 120, w: 260, h: 150, rot: 25 }, bbg: true })] })],
  ['поворот входа, отражение, мягкие края', scr({ slices: [sl({ in: { cx: 170, cy: 95, w: 200, h: 120, rot: 15 }, flip: 'h', soft: { on: true, l: 20, r: 10, t: 15, b: 0, gm: 1.6 }, out: { cx: 200, cy: 120, w: 300, h: 180, rot: 0 } })] })],
  ['трапеция', scr({ slices: [sl({ pts: [[40, 30], [360, 10], [380, 230], [20, 200]] })] })],
  ['маски', scr({ slices: [sl({})], masks: [mk({ shape: 'ellipse', w: 340, h: 200 }), mk({ mode: 'cut', shape: 'rect', w: 80, h: 50, rot: 30 }),
    mk({ mode: 'cut', shape: 'tri', cx: 90, cy: 70, w: 60, h: 50 }), mk({ mode: 'cut', shape: 'hex', cx: 310, cy: 170, w: 70, h: 60 })] })],
];
