// VLP — движок: превращает настройки в аргументы ffmpeg.
// Чистый модуль без зависимостей: работает и в Electron (main), и в тестах на Node.
'use strict';

// ─────────────────────────── Каталог кодеков ───────────────────────────
// Каждый вариант (variant) — отдельный «Format» как в Alley: с альфой или без.
// encoder — имя энкодера ffmpeg, по нему программа проверяет, есть ли он в сборке.
const CODECS = [
  {
    id: 'dxv', name: 'DXV 3', group: 'Resolume',
    containers: ['mov'], align: 4, audio: 'pcm', quality: false,
    variants: [
      { id: 'dxt1', name: 'Normal Quality, No Alpha', alpha: false, encoder: 'dxv' },
      // High Quality (YCoCg): кадры кодирует сама программа (src/engine/dxvhq.js), ffmpeg даёт RGBA
      // DXV HQ: цветность — в половинном размере блоками по 4 строки, поэтому высота кратна 8 (иначе ffmpeg и Resolume ждут на полряда блоков больше)
      { id: 'hq', name: 'High Quality, No Alpha', alpha: false, encoder: 'rawvideo', post: 'dxv-hq', alignH: 8 },
      // DXT5 с альфой: текстуру делает кодировщик HAP Alpha, программа перекладывает её в DXV 3 (src/engine/dxvpost.js)
      { id: 'nqa', name: 'Normal Quality, With Alpha', alpha: true, encoder: 'hap', post: 'dxv-alpha' },
      { id: 'hqa', name: 'High Quality, With Alpha', alpha: true, encoder: 'rawvideo', post: 'dxv-hq', alignH: 8 },
    ],
  },
  {
    id: 'hap', name: 'HAP', group: 'Resolume',
    containers: ['mov'], align: 4, audio: 'pcm', quality: false, chunks: true,
    variants: [
      { id: 'hap', name: 'Hap (Normal Quality, No Alpha)', alpha: false, encoder: 'hap' },
      { id: 'hap_alpha', name: 'Hap Alpha (With Alpha)', alpha: true, encoder: 'hap' },
      { id: 'hap_q', name: 'Hap Q (High Quality, No Alpha)', alpha: false, encoder: 'hap' },
      // Hap Q Alpha: ffmpeg делает Hap Q и отдельно альфу, программа собирает кадры HapM (src/engine/dxvpost.js)
      { id: 'hap_q_alpha', name: 'Hap Q Alpha (High Quality, With Alpha)', alpha: true, encoder: 'hap', post: 'hapm' },
    ],
  },
  {
    id: 'prores', name: 'Apple ProRes', group: 'Монтаж',
    containers: ['mov'], align: 2, audio: 'pcm', quality: false,
    variants: [
      { id: '0', name: 'ProRes 422 Proxy', alpha: false, encoder: 'prores_ks', profile: 0 },
      { id: '1', name: 'ProRes 422 LT', alpha: false, encoder: 'prores_ks', profile: 1 },
      { id: '2', name: 'ProRes 422', alpha: false, encoder: 'prores_ks', profile: 2 },
      { id: '3', name: 'ProRes 422 HQ', alpha: false, encoder: 'prores_ks', profile: 3 },
      { id: '4', name: 'ProRes 4444', alpha: false, encoder: 'prores_ks', profile: 4 },
      { id: '4a', name: 'ProRes 4444 + Alpha', alpha: true, encoder: 'prores_ks', profile: 4 },
      { id: '5', name: 'ProRes 4444 XQ', alpha: false, encoder: 'prores_ks', profile: 5 },
      { id: '5a', name: 'ProRes 4444 XQ + Alpha', alpha: true, encoder: 'prores_ks', profile: 5 },
    ],
  },
  {
    id: 'h264', name: 'H.264 (MP4)', group: 'Веб и плееры',
    containers: ['mp4', 'mov', 'mkv'], align: 2, audio: 'aac', quality: 'x264', speed: true, hw: 'h264',
    variants: [
      { id: 'high', name: 'High Profile (лучшее качество)', alpha: false, encoder: 'libx264', profile: 'high' },
      { id: 'main', name: 'Main Profile (ТВ, старые плееры)', alpha: false, encoder: 'libx264', profile: 'main' },
      { id: 'baseline', name: 'Baseline (максимальная совместимость)', alpha: false, encoder: 'libx264', profile: 'baseline' },
    ],
  },
  {
    id: 'hevc', name: 'H.265 / HEVC (MP4)', group: 'Веб и плееры',
    containers: ['mp4', 'mov', 'mkv'], align: 2, audio: 'aac', quality: 'x265', speed: true, hw: 'hevc',
    variants: [
      { id: 'main', name: 'Main (8 бит)', alpha: false, encoder: 'libx265', pix: 'yuv420p' },
      { id: 'main10', name: 'Main 10 (10 бит)', alpha: false, encoder: 'libx265', pix: 'yuv420p10le' },
      { id: 'alpha', name: 'С альфой (Apple, только на Mac)', alpha: true, encoder: 'hevc_videotoolbox', onlyMov: true },
    ],
  },
  {
    id: 'vp9', name: 'VP9 (WebM)', group: 'Веб и плееры',
    containers: ['webm'], align: 2, audio: 'opus', quality: 'vp9', speed: true,
    variants: [
      { id: 'yuv', name: 'Без альфы', alpha: false, encoder: 'libvpx-vp9' },
      { id: 'alpha', name: 'С альфой', alpha: true, encoder: 'libvpx-vp9' },
    ],
  },
  {
    id: 'av1', name: 'AV1', group: 'Веб и плееры',
    containers: ['mp4', 'mkv', 'webm'], align: 2, audio: 'aac', quality: 'av1', speed: true,
    variants: [
      { id: '8', name: '8 бит', alpha: false, encoder: 'libsvtav1', pix: 'yuv420p' },
      { id: '10', name: '10 бит', alpha: false, encoder: 'libsvtav1', pix: 'yuv420p10le' },
    ],
  },
  {
    id: 'qtrle', name: 'QuickTime Animation', group: 'Без потерь',
    containers: ['mov'], align: 1, audio: 'pcm', quality: false,
    variants: [
      { id: 'rgb', name: 'Без альфы (RGB)', alpha: false, encoder: 'qtrle' },
      { id: 'rgba', name: 'С альфой (RGBA)', alpha: true, encoder: 'qtrle' },
    ],
  },
  {
    id: 'png', name: 'PNG — последовательность кадров', group: 'Без потерь',
    containers: ['png'], align: 1, audio: null, quality: false, sequence: true,
    variants: [
      { id: 'rgb', name: 'Без альфы (RGB)', alpha: false, encoder: 'png' },
      { id: 'rgba', name: 'С альфой (RGBA)', alpha: true, encoder: 'png' },
    ],
  },
  {
    id: 'gif', name: 'GIF анимация', group: 'Веб и плееры',
    containers: ['gif'], align: 1, audio: null, quality: false,
    variants: [
      { id: 'std', name: '256 цветов', alpha: false, encoder: 'gif' },
    ],
  },
];

const QUALITY_LEVELS = [
  { id: 'max', name: 'Максимальное' },
  { id: 'high', name: 'Высокое' },
  { id: 'normal', name: 'Нормальное' },
  { id: 'low', name: 'Низкое (маленький файл)' },
  { id: 'crf', name: 'Своё (CRF)' },
  { id: 'bitrate', name: 'По битрейту (Мбит/с)' },
];
const CRF = {
  x264: { max: 14, high: 17, normal: 21, low: 26 },
  x265: { max: 16, high: 20, normal: 24, low: 29 },
  vp9: { max: 16, high: 24, normal: 31, low: 40 },
  av1: { max: 18, high: 25, normal: 32, low: 42 },
};
// Бит на пиксель для аппаратных кодеров (у них нет единого CRF)
const BPP = { max: 0.30, high: 0.17, normal: 0.10, low: 0.05 };

const SPEEDS = [
  { id: 'veryslow', name: 'Очень медленно (лучше сжатие)' },
  { id: 'slow', name: 'Медленно' },
  { id: 'medium', name: 'Обычно' },
  { id: 'fast', name: 'Быстро' },
  { id: 'veryfast', name: 'Очень быстро' },
];

const SIZE_PRESETS = [
  { id: '3840x2160', name: '3840 × 2160 (4K UHD)' },
  { id: '2560x1440', name: '2560 × 1440 (QHD)' },
  { id: '1920x1080', name: '1920 × 1080 (Full HD)' },
  { id: '1280x720', name: '1280 × 720 (HD)' },
  { id: '1080x1920', name: '1080 × 1920 (вертикальное)' },
  { id: '1080x1080', name: '1080 × 1080 (квадрат)' },
  { id: '960x540', name: '960 × 540' },
  { id: '640x360', name: '640 × 360' },
];

const FPS_LIST = ['source', 23.976, 24, 25, 29.97, 30, 48, 50, 59.94, 60, 120];

// Переходы для слайдшоу (названия фильтра xfade)
const TRANSITIONS = [
  ['fade', 'Растворение'], ['dissolve', 'Рассыпание'], ['fadeblack', 'Через чёрный'],
  ['fadewhite', 'Через белый'], ['fadegrays', 'Через серое'],
  ['wipeleft', 'Шторка влево'], ['wiperight', 'Шторка вправо'], ['wipeup', 'Шторка вверх'], ['wipedown', 'Шторка вниз'],
  ['slideleft', 'Сдвиг влево'], ['slideright', 'Сдвиг вправо'], ['slideup', 'Сдвиг вверх'], ['slidedown', 'Сдвиг вниз'],
  ['smoothleft', 'Плавно влево'], ['smoothright', 'Плавно вправо'],
  ['coverleft', 'Наезд слева'], ['revealleft', 'Открытие влево'],
  ['circleopen', 'Круг — открытие'], ['circleclose', 'Круг — закрытие'],
  ['vertopen', 'Двери вертикально'], ['horzopen', 'Двери горизонтально'],
  ['radial', 'Радар'], ['diagtl', 'Диагональ'], ['hlslice', 'Полосы'],
  ['pixelize', 'Пикселизация'], ['hblur', 'Размытие'], ['zoomin', 'Приближение'],
  ['squeezeh', 'Сжатие'], ['distance', 'Дистанция'],
];

const DEFAULT_SETTINGS = {
  codec: 'h264', variant: 'high', container: 'mp4',
  // по умолчанию — простой режим: всё как у исходника, меняется только кодек, кодирование самое быстрое
  // (видеокарта, если есть и кадр в её пределах; иначе процессор с самой быстрой скоростью)
  quality: 'high', crf: 18, bitrate: 20, speed: 'veryfast', hw: true, chunks: 'auto',
  size: { mode: 'source', preset: '1920x1080', w: 1920, h: 1080, percent: 50, fit: 'fit', scaler: 'lanczos', bg: 'black' },
  crop: { l: 0, t: 0, r: 0, b: 0 }, cropOn: false, cropFit: 'keep',
  rotate: 0, flipH: false, flipV: false,
  fps: 'source', fpsMode: 'drop', playSpeed: 1, speedMode: 'auto', speedAudio: 'tempo', reverse: false,
  fadeIn: 0, fadeOut: 0,
  audio: { enabled: true, sampleRate: 'source', bitDepth: 16, channels: 'source', bitrate: 256, volume: 0, fadeIn: 0, fadeOut: 0 },
  output: { folder: 'source', name: '' },
};

// ─────────────────────────── Вспомогательные ───────────────────────────
const num = (v, d = 0) => { const n = Number(v); return Number.isFinite(n) ? n : d; };
const r3 = (n) => Math.round(n * 1000) / 1000;
const alignUp = (n, m) => (m > 1 ? Math.ceil(n / m) * m : Math.round(n));
const clamp = (n, a, b) => Math.min(b, Math.max(a, n));

// DXV High Quality (YCoCg): декодер ffmpeg отдаёт кадры с пометкой YCoCg, а свежий ffmpeg такие кадры
// дальше не пускает («Function not implemented»). Снимаем пометку и переводим в RGB точной формулой.
// Плоскости декодера ffmpeg: [0] Y, [1] Cg, [2] Co (полный диапазон, середина 128); после mergeplanes: G=Y, B=Cg, R=Co.
function ycgcoFix(alpha) {
  // DXV High Quality хранит цвет как YCoCg: R = Y+Co−Cg, G = Y+Cg−128, B = Y−Co−Cg+256 (Co, Cg со сдвигом 128).
  // Раньше считали формулой geq — по точке, в 10 раз медленнее распаковки. Теперь colorchannelmixer (таблицы, многопоточно),
  // результат байт в байт тот же. Сдвиги −128 и +256 берём из альфа-канала, равного 255: коэффициенты −128/255 и 256/255.
  // Настоящую альфу (YG10) на это время откладываем в сторону и возвращаем после.
  const mix = 'colorchannelmixer=rr=1:rg=1:rb=-1:ra=0:gr=0:gg=1:gb=1:ga=-128/255:br=-1:bg=1:bb=-1:ba=256/255:aa=1';
  // range=tv на входе — чтобы преобразование 4:2:0 → 4:4:4 не трогало значения; на выходе RGB полного диапазона
  return 'setparams=colorspace=unknown:range=tv,' + (alpha
    ? `format=yuva444p,split[yc][ya];[ya]alphaextract[al];[yc]mergeplanes=0x000102:gbrp,format=gbrap,${mix},format=gbrp[rgb];[rgb][al]alphamerge,format=gbrap`
    : `format=yuv444p,mergeplanes=0x000102:gbrp,format=gbrap,${mix},format=gbrp`) + ',setparams=range=pc';
}
function findCodec(id) { return CODECS.find((c) => c.id === id) || CODECS[0]; }
function findVariant(codec, id) { return codec.variants.find((v) => v.id === id) || codec.variants[0]; }

// Прозрачный источник → формат без альфы: кладём на чёрный (цвет домножаем на альфу).
// Иначе под прозрачными местами остаётся «спрятанный» цвет (часто белый). Обычный DXV с альфой
// ffmpeg уже отдаёт домноженным — его не трогаем, чтобы края не темнели дважды.
function onBlack(info) {
  if (!info || !info.alpha) return null;
  // DXV с альфой (как в Resolume) хранит цвет «как есть», прозрачность отдельно: под прозрачными точками бывает любой цвет
  // (например, синее свечение) — поэтому, как и у всех кодеков, гасим по альфе в чёрный.
  return 'format=gbrap,premultiply=inplace=1,format=gbrp';
}
// DXV хранит цвет не домноженным — переводить ничего не нужно (оставлено для совместимости вызовов)
const fromPremult = () => null;
// VP8/VP9 с альфой: встроенный декодер ffmpeg альфу не читает — нужен libvpx (ставится перед -i)
const alphaDecoder = (info) => (info && info.alpha && /^vp[89]$/.test(info.vcodec || '') ? ['-c:v', info.vcodec === 'vp8' ? 'libvpx' : 'libvpx-vp9'] : []);
function colorArg(bg, alpha) {
  if (!bg || bg === 'transparent') return alpha ? 'black@0' : 'black';
  if (bg === 'black' || bg === 'white') return bg;
  return '0x' + String(bg).replace('#', '');
}

/** Хронометраж: из начала/конца/вырезок середины получаем оставляемые куски. */
function keptRanges(duration, trim) {
  const D = num(duration, 0);
  let a = clamp(num(trim && trim.in, 0), 0, D || 1e9);
  let b = trim && trim.out != null && trim.out !== '' ? num(trim.out, D) : D;
  if (D) b = clamp(b, 0, D);
  if (b <= a) return [];
  const cuts = ((trim && trim.cuts) || [])
    .map((c) => [num(c.start), num(c.end)])
    .filter(([s, e]) => e > s)
    .sort((x, y) => x[0] - y[0]);
  // склеиваем пересекающиеся вырезки
  const merged = [];
  for (const c of cuts) {
    const last = merged[merged.length - 1];
    if (last && c[0] <= last[1]) last[1] = Math.max(last[1], c[1]);
    else merged.push([c[0], c[1]]);
  }
  const out = [];
  let cur = a;
  for (const [s, e] of merged) {
    if (e <= cur) continue;
    if (s >= b) break;
    if (s > cur) out.push([cur, Math.min(s, b)]);
    cur = Math.max(cur, e);
  }
  if (cur < b) out.push([cur, b]);
  return out.filter(([s, e]) => e - s > 0.0005).map(([s, e]) => [r3(s), r3(e)]);
}

/** Итоговый размер кадра и цепочка фильтров масштаба. */
function planSize(srcW, srcH, s, codec, alpha, variant) {
  const sz = s.size || {};
  const scaler = sz.scaler || 'lanczos';
  const pad = colorArg(sz.bg, alpha);
  const filters = [];
  let w = srcW, h = srcH;
  let W, H;
  const mode = sz.mode || 'source';
  if (mode === 'source') { W = w; H = h; }
  else if (mode === 'percent') {
    const p = num(sz.percent, 100) / 100;
    W = Math.max(1, Math.round(w * p)); H = Math.max(1, Math.round(h * p));
  } else {
    let tw, th;
    if (mode === 'preset') [tw, th] = String(sz.preset || '1920x1080').split('x').map(Number);
    else { tw = num(sz.w, 0); th = num(sz.h, 0); }
    if (!tw && !th) { tw = w; th = h; }
    if (!tw) tw = Math.round(th * w / h);
    if (!th) th = Math.round(tw * h / w);
    W = tw; H = th;
  }
  const m = codec.align || 1, mh = (variant && variant.alignH) || m;
  const AW = alignUp(W, m), AH = alignUp(H, mh);
  const fit = mode === 'source' || mode === 'percent' ? 'stretch' : (sz.fit || 'fit');
  const needScale = W !== w || H !== h;
  if (fit === 'fit' && needScale) {
    filters.push(`scale=${W}:${H}:force_original_aspect_ratio=decrease:flags=${scaler}`);
    filters.push(`pad=${AW}:${AH}:(ow-iw)/2:(oh-ih)/2:color=${pad}`);
  } else if (fit === 'fill' && needScale) {
    filters.push(`scale=${W}:${H}:force_original_aspect_ratio=increase:flags=${scaler}`);
    filters.push(`crop=${W}:${H}`);
    if (AW !== W || AH !== H) filters.push(`pad=${AW}:${AH}:(ow-iw)/2:(oh-ih)/2:color=${pad}`);
  } else {
    if (needScale) filters.push(`scale=${W}:${H}:flags=${scaler}`);
    // HAP/DXV требуют кратность 4, H.264 — чётность: добиваем полями, а не искажаем картинку
    if (AW !== W || AH !== H) filters.push(`pad=${AW}:${AH}:(ow-iw)/2:(oh-ih)/2:color=${pad}`);
  }
  return { W: AW, H: AH, filters, aligned: AW !== W || AH !== H };
}

function atempoChain(speed) {
  const out = [];
  let s = speed;
  while (s > 2) { out.push('atempo=2'); s /= 2; }
  while (s < 0.5) { out.push('atempo=0.5'); s /= 0.5; }
  if (Math.abs(s - 1) > 1e-6) out.push(`atempo=${r3(s)}`);
  return out;
}

function containerFor(codec, s, variant) {
  if (variant && variant.onlyMov) return 'mov';
  return codec.containers.includes(s.container) ? s.container : codec.containers[0];
}

/** Аргументы видеоэнкодера. ctx: {W,H,fps,container,caps} */
function videoEncoderArgs(codec, variant, s, ctx) {
  const a = [];
  const q = s.quality || 'high';
  let hwEnc = s.hw && codec.hw && ctx.caps && ctx.caps.hw && ctx.caps.hw[codec.hw];
  // предел разрешения у видеокарты (многие Mac на Intel кодируют H.264 только до 1920×1080) — больше кодирует процессор
  const hwMax = hwEnc && ctx.caps.hwMax && ctx.caps.hwMax[codec.hw];
  if (hwMax && (ctx.W > hwMax.w || ctx.H > hwMax.h || (hwMax.area && ctx.W * ctx.H > hwMax.area))) {
    if (ctx.warnings) ctx.warnings.push(`Видеокарта этого компьютера кодирует ${codec.name} кадр не больше ${hwMax.w}×${hwMax.h}, а здесь ${ctx.W}×${ctx.H} — кодирует процессор.`);
    hwEnc = null;
  }
  const bitrateFor = () => {
    if (q === 'bitrate') return num(s.bitrate, 20) * 1e6;
    const bpp = BPP[q] || BPP.high;
    return Math.round(ctx.W * ctx.H * (ctx.fps || 25) * bpp);
  };
  const rateArgs = (bps, mode) => {
    const k = (x) => `${Math.round(x / 1000)}k`;
    if (mode === 'cbr') return ['-b:v', k(bps), '-minrate', k(bps), '-maxrate', k(bps), '-bufsize', k(bps)];
    return ['-b:v', k(bps), '-maxrate', k(bps * 1.5), '-bufsize', k(bps * 2)];
  };
  switch (codec.id) {
    case 'dxv':
      if (variant.post === 'dxv-hq') a.push('-c:v', 'rawvideo', '-pix_fmt', 'rgb24'); // заглушка: настоящие кадры пишет NAlley
      else if (variant.post === 'dxv-alpha') a.push('-c:v', 'hap', '-format', 'hap_alpha', '-compressor', 'none', '-chunks', '1', '-pix_fmt', 'rgba');
      else a.push('-c:v', 'dxv', '-pix_fmt', 'rgba');
      break;
    case 'hap': {
      if (variant.post === 'hapm') { a.push('-c:v', 'hap', '-format', 'hap_q', '-compressor', 'none', '-chunks', '1', '-pix_fmt', 'rgba'); break; }
      const fmt = variant.id;
      a.push('-c:v', 'hap', '-format', fmt, '-compressor', 'snappy');
      let chunks = s.chunks === 'auto' || !s.chunks ? 0 : num(s.chunks, 1);
      if (!chunks) chunks = ctx.W * ctx.H >= 3840 * 2160 ? 8 : ctx.W * ctx.H >= 1920 * 1080 ? 4 : 1;
      a.push('-chunks', String(clamp(chunks, 1, 64)), '-pix_fmt', 'rgba');
      break;
    }
    case 'prores': {
      const p = variant.profile;
      a.push('-c:v', 'prores_ks', '-profile:v', String(p), '-vendor', 'apl0');
      if (variant.alpha) a.push('-pix_fmt', 'yuva444p10le', '-alpha_bits', '16');
      else a.push('-pix_fmt', p >= 4 ? 'yuv444p10le' : 'yuv422p10le');
      break;
    }
    case 'h264':
      if (hwEnc) {
        const vt = hwEnc === 'h264_videotoolbox';
        // VideoToolbox: только средний битрейт — ограничение пика часть версий macOS отвергает
        a.push('-c:v', hwEnc, ...(vt ? ['-b:v', `${Math.round(bitrateFor() / 1000)}k`] : rateArgs(bitrateFor(), 'vbr')), '-pix_fmt', 'yuv420p');
        if (vt) a.push('-allow_sw', '1');
        a.push('-profile:v', variant.profile);
      } else {
        a.push('-c:v', 'libx264', '-preset', s.speed || 'medium', '-profile:v', variant.profile, '-pix_fmt', 'yuv420p');
        if (q === 'bitrate') a.push(...rateArgs(bitrateFor(), s.bitrateMode || 'vbr'));
        else a.push('-crf', String(q === 'crf' ? num(s.crf, 18) : CRF.x264[q] || 17));
      }
      break;
    case 'hevc':
      if (variant.alpha) {
        a.push('-c:v', 'hevc_videotoolbox', '-alpha_quality', '0.75', '-pix_fmt', 'bgra',
          ...rateArgs(bitrateFor(), 'vbr'), '-allow_sw', '1');
      } else if (hwEnc) {
        a.push('-c:v', hwEnc, ...(hwEnc === 'hevc_videotoolbox' ? ['-b:v', `${Math.round(bitrateFor() / 1000)}k`] : rateArgs(bitrateFor(), 'vbr')), '-pix_fmt', variant.pix === 'yuv420p10le' && hwEnc !== 'hevc_videotoolbox' ? 'p010le' : variant.pix);
        if (hwEnc === 'hevc_videotoolbox') a.push('-allow_sw', '1');
      } else {
        a.push('-c:v', 'libx265', '-preset', s.speed || 'medium', '-pix_fmt', variant.pix, '-x265-params', 'log-level=error');
        if (q === 'bitrate') a.push(...rateArgs(bitrateFor(), 'vbr'));
        else a.push('-crf', String(q === 'crf' ? num(s.crf, 20) : CRF.x265[q] || 20));
      }
      if (ctx.container !== 'mkv') a.push('-tag:v', 'hvc1');
      break;
    case 'vp9': {
      const cpu = { veryslow: 0, slow: 1, medium: 2, fast: 4, veryfast: 6 }[s.speed || 'medium'];
      a.push('-c:v', 'libvpx-vp9', '-pix_fmt', variant.alpha ? 'yuva420p' : 'yuv420p', '-row-mt', '1',
        '-deadline', 'good', '-cpu-used', String(cpu));
      if (q === 'bitrate') a.push(...rateArgs(bitrateFor(), 'vbr'));
      else a.push('-crf', String(q === 'crf' ? num(s.crf, 30) : CRF.vp9[q] || 24), '-b:v', '0');
      break;
    }
    case 'av1': {
      const pr = { veryslow: 3, slow: 5, medium: 7, fast: 9, veryfast: 11 }[s.speed || 'medium'];
      a.push('-c:v', 'libsvtav1', '-preset', String(pr), '-pix_fmt', variant.pix);
      if (q === 'bitrate') a.push('-b:v', `${Math.round(bitrateFor() / 1000)}k`);
      else a.push('-crf', String(q === 'crf' ? num(s.crf, 30) : CRF.av1[q] || 25));
      break;
    }
    case 'qtrle':
      a.push('-c:v', 'qtrle', '-pix_fmt', variant.alpha ? 'argb' : 'rgb24');
      break;
    case 'png':
      a.push('-c:v', 'png', '-pix_fmt', variant.alpha ? 'rgba' : 'rgb24');
      break;
    case 'gif':
      a.push('-c:v', 'gif', '-loop', '0');
      break;
  }
  if ((ctx.container === 'mp4' || ctx.container === 'mov') && !['png', 'gif'].includes(codec.id)) a.push('-movflags', '+faststart');
  return a;
}

function audioEncoderArgs(codec, s, container) {
  const au = s.audio || {};
  const a = [];
  let kind = codec.audio;
  if (container === 'mkv' && kind === 'pcm') kind = 'aac';
  if (container === 'mp4' && kind === 'pcm') kind = 'aac';
  if (kind === 'pcm') a.push('-c:a', num(au.bitDepth, 16) === 24 ? 'pcm_s24le' : 'pcm_s16le');
  else if (kind === 'opus') a.push('-c:a', 'libopus', '-b:a', `${num(au.bitrate, 192)}k`);
  else a.push('-c:a', 'aac', '-b:a', `${num(au.bitrate, 256)}k`);
  if (au.sampleRate && au.sampleRate !== 'source') {
    // opus работает только с 48 кГц
    a.push('-ar', kind === 'opus' ? '48000' : String(au.sampleRate));
  } else if (kind === 'opus') a.push('-ar', '48000');
  if (au.channels && au.channels !== 'source') a.push('-ac', String(au.channels));
  return a;
}

// ─────────────────────────── Конвертация видео ───────────────────────────
/**
 * job: { input, info:{duration,width,height,fps,hasAudio,rotation}, trim:{in,out,cuts}, settings, output }
 * Возвращает { args, duration, width, height, warnings }
 */
function buildConvert(job, caps = {}) {
  const s = mergeSettings(job.settings);
  const info = job.info || {};
  const codec = findCodec(s.codec);
  const variant = findVariant(codec, s.variant);
  if (variant.blocked) throw new Error(variant.blocked);
  const container = containerFor(codec, s, variant);
  const alpha = !!variant.alpha;
  const warnings = [];

  const D = num(info.duration, 0);
  const ranges = keptRanges(D, job.trim);
  if (!ranges.length) throw new Error('После обрезки не осталось видео — проверьте начало, конец и вырезки.');

  // исходный размер с учётом поворота из метаданных телефона
  let sw = num(info.width, 1920), sh = num(info.height, 1080);
  if (Math.abs(num(info.rotation, 0)) % 180 === 90) [sw, sh] = [sh, sw];
  // обрезка применяется только когда включена (ножницы); числа при выключенной запоминаются
  const c = s.cropOn ? (s.crop || {}) : {};
  const cl = num(c.l), ct = num(c.t), cr = num(c.r), cb = num(c.b);
  let w = Math.max(2, sw - cl - cr), h = Math.max(2, sh - ct - cb);
  const rot = ((num(s.rotate, 0) % 360) + 360) % 360;
  if (rot === 90 || rot === 270) [w, h] = [h, w];
  // после обрезки: «Растянуть до исходного» — масштаб обратно до размера исходника (если размер не задан отдельно)
  let sizeS = s;
  if (s.cropFit === 'source' && (cl || ct || cr || cb) && (!s.size || s.size.mode === 'source')) {
    let ow = sw, oh = sh;
    if (rot === 90 || rot === 270) [ow, oh] = [oh, ow];
    sizeS = Object.assign({}, s, { size: Object.assign({}, s.size, { mode: 'custom', w: ow, h: oh, fit: 'stretch' }) });
  }
  const size = planSize(w, h, sizeS, codec, alpha, variant);
  if (size.aligned) warnings.push(`Размер подогнан до ${size.W}×${size.H} (кодеку нужна кратность ${codec.align}${variant && variant.alignH ? `, по высоте — ${variant.alignH}` : ''}).`);

  const srcFps = num(info.fps, 25) || 25;
  const outFps = s.fps === 'source' || !s.fps ? srcFps : num(s.fps, srcFps);
  const fpsChange = s.fps !== 'source' && !!s.fps && Math.abs(outFps - srcFps) > 0.001;
  // Способ смены частоты: drop — дублировать/пропускать кадры; blend — смешивание соседних кадров;
  // mci — интерполяция движения (новые промежуточные кадры); conform — все кадры сохраняются, меняется скорость
  const fpsMode = fpsChange ? (s.fpsMode || 'drop') : 'drop';
  const conform = fpsMode === 'conform' ? outFps / srcFps : 1;
  const playSpeed = clamp(num(s.playSpeed, 1) * conform, 0.1, 64);
  const hasAudio = !!info.hasAudio && s.audio && s.audio.enabled !== false && codec.audio;

  // ── вход: быстрый переход к первому оставляемому куску
  const args = ['-hide_banner', '-y', '-nostdin'];
  const first = ranges[0][0];
  const last = ranges[ranges.length - 1][1];
  // картинка (PNG, JPG…): неподвижный клип — кадр повторяется нужное время
  const still = !!info.isImage;
  const seek = !still && first > 0.001 ? first : 0;
  if (still) args.push('-loop', '1', '-framerate', String(srcFps), '-t', String(r3(last)));
  else {
    if (seek) args.push('-ss', String(seek));
    if (D && last < D - 0.001) args.push('-t', String(r3(last - seek)));
  }
  args.push(...alphaDecoder(info), '-i', job.input);
  const rel = ranges.map(([a, b]) => [r3(a - seek), r3(b - seek)]);
  const keptDur = rel.reduce((t, [a, b]) => t + (b - a), 0);
  const outDur = keptDur / playSpeed;

  // ── видео-цепочка
  const graph = [];
  let vLabel = '0:v:0', aLabel = '0:a:0';
  if (rel.length > 1) {
    // вырезки из середины: режем на куски и склеиваем
    const parts = [];
    rel.forEach(([a, b], i) => {
      graph.push(`[0:v:0]trim=start=${a}:end=${b},setpts=PTS-STARTPTS[v${i}]`);
      if (hasAudio) graph.push(`[0:a:0]atrim=start=${a}:end=${b},asetpts=PTS-STARTPTS[a${i}]`);
      parts.push(`[v${i}]` + (hasAudio ? `[a${i}]` : ''));
    });
    graph.push(`${parts.join('')}concat=n=${rel.length}:v=1:a=${hasAudio ? 1 : 0}[vc]` + (hasAudio ? '[ac]' : ''));
    vLabel = 'vc'; aLabel = 'ac';
  }

  const vf = [];
  if (info.ycgco) vf.push(ycgcoFix(!!info.alpha));
  if (!alpha && onBlack(info)) vf.push(onBlack(info));
  if (alpha && fromPremult(info)) vf.push(fromPremult(info));
  if (cl || ct || cr || cb) vf.push(`crop=${sw - cl - cr}:${sh - ct - cb}:${cl}:${ct}`);
  if (rot === 90) vf.push('transpose=1');
  else if (rot === 180) vf.push('transpose=1,transpose=1');
  else if (rot === 270) vf.push('transpose=2');
  if (s.flipH) vf.push('hflip');
  if (s.flipV) vf.push('vflip');
  if (s.reverse) { vf.push('reverse'); warnings.push('Реверс держит всё видео в памяти — для длинных роликов нужен большой объём ОЗУ.'); }
  // Скорость и частота: время сдвигаем setpts, кадры под новую частоту строит выбранный способ.
  // speedMode: simple — повтор/пропуск; blend — смешивание; mci — дорисовка кадров (интерполяция движения);
  // blur — размытие движения при ускорении (пропущенные кадры смешиваются в шлейф)
  const retime = Math.abs(playSpeed - 1) > 1e-6;
  // «Авто»: замедление — дорисовка кадров, ускорение — размытие движения
  let sm = s.speedMode || 'auto';
  if (sm === 'auto') sm = playSpeed < 1 ? 'mci' : 'blur';
  const method = retime ? sm : (fpsMode === 'conform' ? 'drop' : fpsMode);
  if (retime && method === 'blur' && playSpeed > 1.01) vf.push(`tmix=frames=${clamp(Math.round(playSpeed), 2, 16)}`);
  if (retime) vf.push(`setpts=PTS/${r3(playSpeed)}`);
  if (retime || fpsChange) {
    if (method === 'mci') { vf.push(`minterpolate=fps=${outFps}:mi_mode=mci:mc_mode=aobmc:me_mode=bidir:vsbmc=1`); warnings.push('Дорисовка кадров считает каждый новый кадр — это в разы дольше обычной конвертации.'); }
    else if (method === 'blend') vf.push(`framerate=fps=${outFps}`);
    else vf.push(`fps=${outFps}`);
  }
  if (alpha) vf.push('format=rgba');
  vf.push(...size.filters);
  // DXV с альфой: после ffmpeg кадры перекладываются в DXV (поля до кратности 16 добавит src/engine/dxvpost.js)
  if (variant.post === 'dxv-alpha') vf.push('format=rgba'); // DXV DXT5: цвет «как есть», прозрачность отдельно — как у Resolume; //фу
  const post = variant.post ? { kind: variant.post, show: { w: size.W, h: size.H } } : null;
  const fi = num(s.fadeIn), fo = num(s.fadeOut);
  if (fi > 0) vf.push(`fade=t=in:st=0:d=${fi}${alpha ? ':alpha=1' : ''}`);
  if (fo > 0) vf.push(`fade=t=out:st=${r3(Math.max(0, outDur - fo))}:d=${fo}${alpha ? ':alpha=1' : ''}`);
  vf.push('setsar=1');
  if (codec.id === 'gif') {
    vf.push('split[g1][g2];[g1]palettegen=stats_mode=diff[pal];[g2][pal]paletteuse=dither=sierra2_4a');
  }
  graph.push(`[${vLabel}]${vf.join(',')}[vout]`);

  if (hasAudio) {
    const af = [];
    const au = s.audio || {};
    if (Math.abs(playSpeed - 1) > 1e-6) {
      if (s.speedAudio === 'pitch') {
        // как плёнка: быстрее — выше, медленнее — ниже
        const sr = num(info.sampleRate, 48000) || 48000;
        af.push(`asetrate=${Math.round(sr * playSpeed)}`, `aresample=${sr}`);
      } else af.push(...atempoChain(playSpeed));
    }
    if (s.reverse) af.push('areverse');
    if (num(au.volume)) af.push(`volume=${num(au.volume)}dB`);
    const afi = num(au.fadeIn) || fi, afo = num(au.fadeOut) || fo;
    if (afi > 0) af.push(`afade=t=in:st=0:d=${afi}`);
    if (afo > 0) af.push(`afade=t=out:st=${r3(Math.max(0, outDur - afo))}:d=${afo}`);
    graph.push(`[${aLabel}]${af.length ? af.join(',') : 'anull'}[aout]`);
  }

  args.push('-filter_complex', graph.join(';'), '-map', '[vout]');
  if (hasAudio) args.push('-map', '[aout]');
  args.push('-map_metadata', '-1');

  args.push(...videoEncoderArgs(codec, variant, s, { W: size.W, H: size.H, fps: outFps, container, caps, warnings }));
  if (codec.id === 'dxv') args.push('-strict', 'experimental');
  if (hasAudio) args.push(...audioEncoderArgs(codec, s, container));
  else args.push('-an');
  if (codec.sequence) args.push('-f', 'image2', '-start_number', '0');
  args.push('-progress', 'pipe:1', '-stats_period', '0.25');
  args.push(job.output);

  return { args, duration: outDur, width: size.W, height: size.H, fps: outFps, container, warnings, post };
}

// ─────────────────────────── Видео из картинок ───────────────────────────
/**
 * job: { images:[{path, duration?}], slide: {mode:'slides'|'sequence', duration, fps, w, h, fit, bg, scaler,
 *        transition:{enabled,type,duration}, fadeIn, fadeOut, audio:{path, loop, fadeOut}}, settings, output }
 * Возвращает { args, duration, files:[{name, content}] } — files пишутся во временную папку перед запуском,
 * в args они обозначены как {{tmp:имя}}.
 */
function buildSlideshow(job, caps = {}) {
  const s = mergeSettings(job.settings);
  const sl = Object.assign({ mode: 'slides', duration: 5, fps: 25, w: 1920, h: 1080, fit: 'fit', bg: 'black',
    scaler: 'lanczos', transition: { enabled: true, type: 'fade', duration: 1 } }, job.slide || {});
  const codec = findCodec(s.codec);
  const variant = findVariant(codec, s.variant);
  if (variant.blocked) throw new Error(variant.blocked);
  const container = containerFor(codec, s, variant);
  const alpha = !!variant.alpha;
  const images = (job.images || []).filter((i) => i && i.path);
  if (!images.length) throw new Error('Добавьте картинки.');
  const fps = num(sl.fps, 25) || 25;
  const W = alignUp(num(sl.w, 1920), codec.align || 1);
  const H = alignUp(num(sl.h, 1080), (variant && variant.alignH) || codec.align || 1);
  const keepTransparent = alpha && (sl.bg === 'transparent' || !sl.bg);
  const work = 'yuva444p';
  const args = ['-hide_banner', '-y', '-nostdin'];
  const files = [];
  const graph = [];
  const scaleChain = (inLabel, outLabel) => {
    const f = [`format=${work === 'yuva444p' ? 'rgba' : work}`];
    if (sl.fit === 'fill') f.push(`scale=${W}:${H}:force_original_aspect_ratio=increase:flags=${sl.scaler}`, `crop=${W}:${H}`);
    else if (sl.fit === 'stretch') f.push(`scale=${W}:${H}:flags=${sl.scaler}`);
    else f.push(`scale=${W}:${H}:force_original_aspect_ratio=decrease:flags=${sl.scaler}`, `pad=${W}:${H}:(ow-iw)/2:(oh-ih)/2:color=black@0`);
    f.push('setsar=1', `format=${work}`);
    return `[${inLabel}]${f.join(',')}[${outLabel}]`;
  };

  let total;
  let inputCount = 0;
  if (sl.mode === 'sequence') {
    // каждая картинка = один кадр (как секвенция из After Effects)
    const d = 1 / fps;
    let list = 'ffconcat version 1.0\n';
    for (const im of images) list += `file '${escConcat(im.path)}'\nduration ${d.toFixed(6)}\n`;
    list += `file '${escConcat(images[images.length - 1].path)}'\n`;
    files.push({ name: 'sequence.ffconcat', content: list });
    args.push('-f', 'concat', '-safe', '0', '-i', '{{tmp:sequence.ffconcat}}');
    inputCount = 1;
    total = images.length / fps;
    graph.push(scaleChain('0:v', 'seq0'));
    graph.push(`[seq0]fps=${fps},trim=duration=${r3(total)}[slides]`);
  } else {
    const defD = Math.max(0.04, num(sl.duration, 5));
    const durs = images.map((im) => Math.max(0.04, num(im.duration, 0) || defD));
    const tr = sl.transition || {};
    let td = tr.enabled && images.length > 1 ? Math.max(0, num(tr.duration, 1)) : 0;
    if (td) td = Math.min(td, Math.min(...durs) * 0.5);
    images.forEach((im, i) => {
      args.push('-loop', '1', '-framerate', String(fps), '-t', String(r3(durs[i])), '-i', im.path);
      graph.push(scaleChain(`${i}:v`, `p${i}`).replace(`[p${i}]`, `,fps=${fps},settb=AVTB[p${i}]`));
    });
    inputCount = images.length;
    if (images.length === 1) {
      graph.push('[p0]null[slides]');
      total = durs[0];
    } else if (td > 0) {
      let prev = 'p0';
      let len = durs[0];
      for (let i = 1; i < images.length; i++) {
        const off = r3(len - td);
        const out = i === images.length - 1 ? 'slides' : `x${i}`;
        graph.push(`[${prev}][p${i}]xfade=transition=${tr.type || 'fade'}:duration=${r3(td)}:offset=${off}[${out}]`);
        len = len + durs[i] - td;
        prev = out;
      }
      total = len;
    } else {
      graph.push(images.map((_, i) => `[p${i}]`).join('') + `concat=n=${images.length}:v=1:a=0[slides]`);
      total = durs.reduce((a, b) => a + b, 0);
    }
  }

  // затемнения начала/конца (в прозрачность, потом под ними фон)
  const tail = [];
  const fi = num(sl.fadeIn), fo = num(sl.fadeOut);
  if (fi > 0) tail.push(`fade=t=in:st=0:d=${fi}:alpha=1`);
  if (fo > 0) tail.push(`fade=t=out:st=${r3(Math.max(0, total - fo))}:d=${fo}:alpha=1`);
  graph.push(`[slides]${tail.length ? tail.join(',') : 'null'}[sl2]`);

  let vlast = 'sl2';
  if (!keepTransparent) {
    // подкладываем цвет фона под прозрачные части картинок и поля
    const bgc = colorArg(sl.bg === 'transparent' ? 'black' : sl.bg, false);
    graph.push(`color=c=${bgc}:s=${W}x${H}:r=${fps}:d=${r3(total)}[bgc]`);
    graph.push(`[bgc][sl2]overlay=format=auto:shortest=1[comp]`);
    vlast = 'comp';
  }
  const post = ['setsar=1'];
  if (codec.id === 'gif') post.push('split[g1][g2];[g1]palettegen=stats_mode=diff[pal];[g2][pal]paletteuse=dither=sierra2_4a');
  graph.push(`[${vlast}]${post.join(',')}[vout]`);

  // музыка
  const au = sl.audio || {};
  const withAudio = !!au.path && !!codec.audio;
  if (withAudio) {
    if (au.loop) args.push('-stream_loop', '-1');
    args.push('-i', au.path);
    const af = [`atrim=0:${r3(total)}`, 'asetpts=PTS-STARTPTS'];
    const vol = num(au.volume);
    if (vol) af.push(`volume=${vol}dB`);
    const afo = num(au.fadeOut, 0);
    if (afo > 0) af.push(`afade=t=out:st=${r3(Math.max(0, total - afo))}:d=${afo}`);
    if (num(au.fadeIn) > 0) af.push(`afade=t=in:st=0:d=${num(au.fadeIn)}`);
    graph.push(`[${inputCount}:a:0]${af.join(',')}[aout]`);
  }

  args.push('-filter_complex', graph.join(';'), '-map', '[vout]');
  if (withAudio) args.push('-map', '[aout]');
  args.push(...videoEncoderArgs(codec, variant, s, { W, H, fps, container, caps }));
  if (codec.id === 'dxv') args.push('-strict', 'experimental');
  if (withAudio) args.push(...audioEncoderArgs(codec, s, container));
  else args.push('-an');
  args.push('-t', String(r3(total)));
  if (codec.sequence) args.push('-f', 'image2', '-start_number', '0');
  args.push('-progress', 'pipe:1', '-stats_period', '0.25');
  args.push(job.output);
  return { args, duration: total, width: W, height: H, fps, container, files, warnings: [] };
}

// ─────────────────────────── Склейка нескольких роликов ───────────────────────────
/**
 * job: { clips:[{input, info, trim}], merge:{w,h,fps,fit,bg,scaler,transition:{enabled,type,duration}},
 *        settings, output }
 * Каждый ролик приводится к одному размеру/частоте, у роликов без звука подставляется тишина.
 */
function buildMerge(job, caps = {}) {
  const s = mergeSettings(job.settings);
  const codec = findCodec(s.codec);
  const variant = findVariant(codec, s.variant);
  if (variant.blocked) throw new Error(variant.blocked);
  const container = containerFor(codec, s, variant);
  const alpha = !!variant.alpha;
  const clips = (job.clips || []).filter((c) => c && c.input);
  if (clips.length < 1) throw new Error('Добавьте ролики для склейки.');
  const mg = Object.assign({ fit: 'fit', bg: 'black', scaler: 'lanczos', transition: { enabled: false, type: 'fade', duration: 1 } }, job.merge || {});
  const first = clips[0].info || {};
  const fps = num(mg.fps, 0) || num(first.fps, 25) || 25;
  const W = alignUp(num(mg.w, 0) || num(first.width, 1920), codec.align || 1);
  const H = alignUp(num(mg.h, 0) || num(first.height, 1080), (variant && variant.alignH) || codec.align || 1);
  const withAudio = !!codec.audio && s.audio && s.audio.enabled !== false && clips.some((c) => c.info && c.info.hasAudio);
  const pad = colorArg(mg.bg, alpha);
  const work = alpha ? 'yuva444p' : 'yuv444p';
  const args = ['-hide_banner', '-y', '-nostdin'];
  const graph = [];
  const durs = [];
  clips.forEach((c, i) => {
    const D = num(c.info && c.info.duration, 0);
    const ranges = keptRanges(D, c.trim);
    if (!ranges.length) throw new Error(`Ролик ${i + 1}: после обрезки ничего не осталось.`);
    const still = !!(c.info && c.info.isImage); // картинка — неподвижный клип
    const seek = !still && ranges[0][0] > 0.001 ? ranges[0][0] : 0;
    const last = ranges[ranges.length - 1][1];
    if (still) args.push('-loop', '1', '-framerate', String(num(c.info.fps, 25) || 25), '-t', String(r3(last)));
    else {
      if (seek) args.push('-ss', String(seek));
      if (D && last < D - 0.001) args.push('-t', String(r3(last - seek)));
    }
    args.push(...alphaDecoder(c.info), '-i', c.input);
    const rel = ranges.map(([a, b]) => [r3(a - seek), r3(b - seek)]);
    const dur = rel.reduce((t, [a, b]) => t + b - a, 0);
    durs.push(dur);
    const hasA = !!(c.info && c.info.hasAudio);
    let v = `${i}:v:0`, a = `${i}:a:0`;
    if (rel.length > 1) {
      const parts = [];
      rel.forEach(([x, y], k) => {
        graph.push(`[${i}:v:0]trim=start=${x}:end=${y},setpts=PTS-STARTPTS[c${i}v${k}]`);
        if (withAudio && hasA) graph.push(`[${i}:a:0]atrim=start=${x}:end=${y},asetpts=PTS-STARTPTS[c${i}a${k}]`);
        parts.push(`[c${i}v${k}]` + (withAudio && hasA ? `[c${i}a${k}]` : ''));
      });
      graph.push(`${parts.join('')}concat=n=${rel.length}:v=1:a=${withAudio && hasA ? 1 : 0}[c${i}v]` + (withAudio && hasA ? `[c${i}a]` : ''));
      v = `c${i}v`; a = `c${i}a`;
    }
    const f = alpha ? ['format=rgba'] : [];
    if (!alpha && onBlack(c.info)) f.unshift(onBlack(c.info));
    if (alpha && fromPremult(c.info)) f.unshift(fromPremult(c.info));
    if (c.info && c.info.ycgco) f.unshift(ycgcoFix(!!c.info.alpha));
    if (mg.fit === 'fill') f.push(`scale=${W}:${H}:force_original_aspect_ratio=increase:flags=${mg.scaler}`, `crop=${W}:${H}`);
    else if (mg.fit === 'stretch') f.push(`scale=${W}:${H}:flags=${mg.scaler}`);
    else f.push(`scale=${W}:${H}:force_original_aspect_ratio=decrease:flags=${mg.scaler}`, `pad=${W}:${H}:(ow-iw)/2:(oh-ih)/2:color=${pad}`);
    f.push('setsar=1', `fps=${fps}`, `format=${work}`, 'settb=AVTB', `trim=duration=${r3(dur)}`, 'setpts=PTS-STARTPTS');
    graph.push(`[${v}]${f.join(',')}[n${i}v]`);
    if (withAudio) {
      if (hasA) graph.push(`[${a}]aresample=48000,aformat=sample_fmts=fltp:channel_layouts=stereo,atrim=duration=${r3(dur)},apad=whole_dur=${r3(dur)}[n${i}a]`);
      else graph.push(`anullsrc=r=48000:cl=stereo,atrim=duration=${r3(dur)},aformat=sample_fmts=fltp[n${i}a]`);
    }
  });

  const tr = mg.transition || {};
  let td = tr.enabled && clips.length > 1 ? Math.max(0, num(tr.duration, 1)) : 0;
  if (td) td = Math.min(td, Math.min(...durs) * 0.5);
  let total;
  if (clips.length === 1) {
    graph.push('[n0v]null[mv]'); if (withAudio) graph.push('[n0a]anull[ma]');
    total = durs[0];
  } else if (td > 0) {
    let pv = 'n0v', pa = 'n0a', len = durs[0];
    for (let i = 1; i < clips.length; i++) {
      const last = i === clips.length - 1;
      const ov = last ? 'mv' : `xv${i}`, oa = last ? 'ma' : `xa${i}`;
      graph.push(`[${pv}][n${i}v]xfade=transition=${tr.type || 'fade'}:duration=${r3(td)}:offset=${r3(len - td)}[${ov}]`);
      if (withAudio) graph.push(`[${pa}][n${i}a]acrossfade=d=${r3(td)}[${oa}]`);
      len += durs[i] - td; pv = ov; pa = oa;
    }
    total = len;
  } else {
    graph.push(clips.map((_, i) => `[n${i}v]` + (withAudio ? `[n${i}a]` : '')).join('') + `concat=n=${clips.length}:v=1:a=${withAudio ? 1 : 0}[mv]` + (withAudio ? '[ma]' : ''));
    total = durs.reduce((x, y) => x + y, 0);
  }
  const post = [];
  const fi = num(s.fadeIn), fo = num(s.fadeOut);
  if (fi > 0) post.push(`fade=t=in:st=0:d=${fi}${alpha ? ':alpha=1' : ''}`);
  if (fo > 0) post.push(`fade=t=out:st=${r3(Math.max(0, total - fo))}:d=${fo}${alpha ? ':alpha=1' : ''}`);
  post.push('setsar=1');
  if (codec.id === 'gif') post.push('split[g1][g2];[g1]palettegen=stats_mode=diff[pal];[g2][pal]paletteuse=dither=sierra2_4a');
  graph.push(`[mv]${post.join(',')}[vout]`);
  if (withAudio) {
    const af = [];
    if (num(s.audio.volume)) af.push(`volume=${num(s.audio.volume)}dB`);
    if (fi > 0) af.push(`afade=t=in:st=0:d=${fi}`);
    if (fo > 0) af.push(`afade=t=out:st=${r3(Math.max(0, total - fo))}:d=${fo}`);
    graph.push(`[ma]${af.length ? af.join(',') : 'anull'}[aout]`);
  }
  args.push('-filter_complex', graph.join(';'), '-map', '[vout]');
  if (withAudio) args.push('-map', '[aout]');
  args.push(...videoEncoderArgs(codec, variant, s, { W, H, fps, container, caps }));
  if (codec.id === 'dxv') args.push('-strict', 'experimental');
  if (withAudio) args.push(...audioEncoderArgs(codec, s, container));
  else args.push('-an');
  if (codec.sequence) args.push('-f', 'image2', '-start_number', '0');
  args.push('-progress', 'pipe:1', '-stats_period', '0.25');
  args.push(job.output);
  return { args, duration: total, width: W, height: H, fps, container, files: [], warnings: [] };
}

/** Прокси для просмотра/плеера: то, что Chromium не играет (HAP, DXV, ProRes…) → H.264. */
function buildProxy(input, output, opts = {}) {
  const maxW = opts.maxW || 1280;
  const crf = opts.crf || 26;
  const alpha = !!opts.alpha;
  const a = ['-hide_banner', '-y', '-nostdin', '-i', input,
    '-vf', `scale='min(${maxW},iw)':-2:flags=bicubic`];
  if (alpha) a.push('-c:v', 'libvpx-vp9', '-pix_fmt', 'yuva420p', '-deadline', 'realtime', '-cpu-used', '8', '-crf', String(crf + 6), '-b:v', '0', '-row-mt', '1', '-c:a', 'libopus', '-b:a', '160k', '-ar', '48000');
  else a.push('-c:v', 'libx264', '-preset', opts.preset || 'ultrafast', '-tune', 'fastdecode', '-crf', String(crf), '-pix_fmt', 'yuv420p', '-g', '25', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart');
  a.push('-progress', 'pipe:1', '-stats_period', '0.25', output);
  return a;
}

function escConcat(p) { return String(p).replace(/\\/g, '/').replace(/'/g, "'\\''"); }

function mergeSettings(s) {
  const d = JSON.parse(JSON.stringify(DEFAULT_SETTINGS));
  const src = s || {};
  for (const k of Object.keys(src)) {
    if (src[k] && typeof src[k] === 'object' && !Array.isArray(src[k]) && d[k] && typeof d[k] === 'object') d[k] = Object.assign(d[k], src[k]);
    else d[k] = src[k];
  }
  return d;
}

/** Расширение итогового файла (для PNG — шаблон кадров). */
function outputExt(settings) {
  const s = mergeSettings(settings);
  const codec = findCodec(s.codec);
  const variant = findVariant(codec, s.variant);
  return containerFor(codec, s, variant);
}

/** Встроенные пресеты в духе Alley. */
const PRESETS = [
  { name: 'DXV Normal Quality No Alpha', s: { codec: 'dxv', variant: 'dxt1' } },
  { name: 'HAP', s: { codec: 'hap', variant: 'hap' } },
  { name: 'HAP Alpha', s: { codec: 'hap', variant: 'hap_alpha' } },
  { name: 'HAP Q', s: { codec: 'hap', variant: 'hap_q' } },
  { name: 'ProRes 422 HQ', s: { codec: 'prores', variant: '3' } },
  { name: 'ProRes 4444 + Alpha', s: { codec: 'prores', variant: '4a' } },
  { name: 'MP4 H.264 — высокое качество', s: { codec: 'h264', variant: 'high', quality: 'high', container: 'mp4' } },
  { name: 'MP4 H.264 — для соцсетей (8 Мбит)', s: { codec: 'h264', variant: 'high', quality: 'bitrate', bitrate: 8, container: 'mp4' } },
  { name: 'MP4 H.265 — маленький файл', s: { codec: 'hevc', variant: 'main', quality: 'normal', container: 'mp4' } },
  { name: 'WebM VP9 с альфой', s: { codec: 'vp9', variant: 'alpha', quality: 'high' } },
  { name: 'PNG-кадры с альфой', s: { codec: 'png', variant: 'rgba' } },
  { name: 'GIF 480 px', s: { codec: 'gif', variant: 'std', fps: 15, size: { mode: 'custom', w: 480, h: 0, fit: 'fit' } } },
];

module.exports = {
  CODECS, QUALITY_LEVELS, SPEEDS, SIZE_PRESETS, FPS_LIST, TRANSITIONS, DEFAULT_SETTINGS, PRESETS,
  buildConvert, buildSlideshow, buildMerge, ycgcoFix, buildProxy, keptRanges, mergeSettings, outputExt, findCodec, findVariant,
};
