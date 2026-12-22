'use strict';
// Понятное объяснение ошибки ffmpeg: что случилось и что сделать — по-русски и по-английски.
// Сырой текст ffmpeg остаётся в «Подробностях». Порядок правил важен: сначала самые точные.
// ctx: { codec, hw (имя аппаратного кодировщика или ''), W, H, container, input, output }

const GPU = /nvenc|qsv|amf|videotoolbox|vaapi/i;

const RULES = [
  // ── ffmpeg и запуск
  { pri: 1, re: /ffmpeg не найден|spawn .*ENOENT|Не удалось запустить ffmpeg/i,
    ru: ['Не найден ffmpeg — программа не может кодировать.', 'Переустановите VLP или укажите папку с ffmpeg в настройках (⚙).'],
    en: ['ffmpeg was not found — the program cannot encode.', 'Reinstall VLP or set the ffmpeg folder in Settings (⚙).'] },
  // ── диск и файлы
  { pri: 1, re: /No space left on device/i,
    ru: ['На диске закончилось место.', 'Освободите место или выберите другую папку для сохранения.'],
    en: ['The disk is full.', 'Free some space or choose another output folder.'] },
  { pri: 1, re: /Permission denied|EACCES|EPERM|^(?!Error while filtering).*Operation not permitted/im,
    ru: ['Нет прав на запись в папку (или файл открыт в другой программе).', 'Выберите другую папку для сохранения или закройте программу, в которой открыт файл.'],
    en: ['No permission to write to the folder (or the file is open in another program).', 'Choose another output folder or close the program that has the file open.'] },
  { re: /Error opening output file|Could not open file .* for writing|Failed to open .* for writing|Unable to (open|create) .*output/i,
    ru: ['Не удалось создать готовый файл: папка для сохранения недоступна (удалена, отключён диск или нет прав).', 'Выберите другую папку для сохранения в разделе «Сохранение».'],
    en: ['Could not create the output file: the output folder is unavailable (deleted, drive disconnected or no permission).', 'Choose another output folder in the Output section.'] },
  { re: /No such file or directory|does not exist|ENOENT/i,
    ru: ['Файл не найден — его переместили, переименовали или отключили диск.', 'Проверьте, что исходный файл на месте, и добавьте его заново.'],
    en: ['File not found — it was moved, renamed or the drive was disconnected.', 'Check that the source file is in place and add it again.'] },
  { re: /moov atom not found|^(?!Error while filtering).*Invalid data found when processing input|truncat|partial file|Header missing/im,
    ru: ['Исходный файл повреждён или не дописан до конца.', 'Проверьте, открывается ли файл в другом плеере. Если файл копировался — скопируйте заново.'],
    en: ['The source file is damaged or incomplete.', 'Check whether it opens in another player. If it was copied, copy it again.'] },
  { re: /Decode error rate|Error while decoding|corrupt|concealing|Invalid NAL|missing picture/i,
    ru: ['Часть кадров исходника не читается (файл повреждён или кодек исходника не поддерживается).', 'Попробуйте открыть исходник в другом плеере; если он тоже спотыкается — файл повреждён.'],
    en: ['Some source frames cannot be read (the file is damaged or its codec is not supported).', 'Try the source in another player; if it stumbles there too, the file is damaged.'] },
  // ── видеокарта
  { pri: 1, re: /No (NVENC )?capable devices|OpenEncodeSessionEx failed|out of memory.*(nvenc|cuda)|CUDA_ERROR|incompatible client key|nvEncodeAPI|Cannot load (nvcuda|libcuda|nvEncodeAPI)|Driver does not support|minimum required Nvidia driver/i,
    ru: ['Видеокарта NVIDIA не смогла начать кодирование (занята другой программой, не хватает видеопамяти или устарел драйвер).', 'Закройте программы, которые используют видеокарту (OBS, игры, Resolume), обновите драйвер NVIDIA или переключите на CPU.'],
    en: ['The NVIDIA GPU could not start encoding (busy with another program, not enough video memory or an outdated driver).', 'Close programs that use the GPU (OBS, games, Resolume), update the NVIDIA driver or switch to CPU.'] },
  { pri: 1, re: /cannot create compression session|VTCompressionSession|-1290[0-9]|Error setting .* property/i,
    ru: ['Видеокарта Mac (VideoToolbox) не приняла эти настройки — чаще всего слишком большой кадр для неё.', 'Переключите на CPU или уменьшите кадр (на Mac с Intel — до 1920 × 1080 или 4096 × 2304).'],
    en: ['The Mac GPU (VideoToolbox) rejected these settings — most often the frame is too large for it.', 'Switch to CPU or make the frame smaller (on Intel Macs up to 1920 × 1080 or 4096 × 2304).'] },
  { pri: 1, re: /(qsv|MFX|mfx).*(error|fail)|Error initializing an internal MFX session|unsupported .*qsv/i,
    ru: ['Видеокарта Intel (Quick Sync) не смогла кодировать эти настройки.', 'Переключите на CPU или уменьшите кадр; при повторении обновите драйвер Intel.'],
    en: ['The Intel GPU (Quick Sync) could not encode with these settings.', 'Switch to CPU or make the frame smaller; if it keeps happening, update the Intel driver.'] },
  { pri: 1, re: /amf.*(error|fail)|AMF_|Failed to initialize AMF/i,
    ru: ['Видеокарта AMD (AMF) не смогла кодировать эти настройки.', 'Переключите на CPU или уменьшите кадр; при повторении обновите драйвер AMD.'],
    en: ['The AMD GPU (AMF) could not encode with these settings.', 'Switch to CPU or make the frame smaller; if it keeps happening, update the AMD driver.'] },
  // ── размер кадра
  { re: /(width|height).*(not divisible|must be (a )?multiple|odd|even)|not divisible by 2|dimensions not set|Picture (width|height).*invalid/i,
    ru: ['Размер кадра не подходит кодеку: ширина и высота должны быть чётными (а у некоторых кодеков — кратными 4 или 16).', 'Задайте размер на 1–2 точки больше или меньше, например 1920 × 1080 вместо 1919 × 1079.'],
    en: ['The frame size does not suit the codec: width and height must be even (some codecs need multiples of 4 or 16).', 'Change the size by 1–2 pixels, e.g. 1920 × 1080 instead of 1919 × 1079.'] },
  { re: /invalid width x height|(width|height|resolution|dimension|frame size).*(too (large|big)|exceed|not supported|out of range|unsupported)|exceeds .* (limit|maximum)|Invalid (frame )?dimensions|too many macroblocks|MB rate/i,
    ru: ['Кадр слишком большой для этого кодека.', 'Уменьшите размер кадра или выберите другой кодек — пределы есть в «Инструкции» → «Пределы разрешения».'],
    en: ['The frame is too large for this codec.', 'Make the frame smaller or choose another codec — see Help → Resolution Limits.'] },
  // ── контейнер
  { re: /Could not find tag for codec|codec not currently supported in container|not supported in (this|the) container|Could not write header|incorrect codec parameters/i,
    ru: ['Этот кодек нельзя положить в выбранный тип файла (контейнер).', 'Выберите другой контейнер: .mov или .mkv подходят почти для всего.'],
    en: ['This codec cannot be stored in the chosen file type (container).', 'Choose another container: .mov or .mkv work for almost everything.'] },
  // ── память
  { pri: 1, re: /Cannot allocate memory|Memory allocation error|Failed to allocate|out of memory|ENOMEM|std::bad_alloc|Killed/i,
    ru: ['Не хватило памяти — кадр слишком большой для этого кодека или компьютера.', 'Уменьшите размер кадра, закройте другие программы или ставьте в очередь по одному файлу («Одновременно: 1»).'],
    en: ['Out of memory — the frame is too large for this codec or computer.', 'Make the frame smaller, close other programs or run one file at a time (“Concurrent: 1”).'] },
  // ── звук
  { re: /(audio|sample rate|channel layout|Specified sample rate).*(not supported|invalid|unsupported)|Unsupported channel layout|Invalid audio stream|Error while opening encoder for output stream #\d+:1/i,
    ru: ['Звук исходника не подходит для выбранного формата.', 'В разделе «Звук» поставьте частоту 48 000 Гц и 2 канала (стерео) или отключите звук.'],
    en: ['The source audio does not suit the chosen format.', 'In Audio set 48,000 Hz and 2 channels (stereo), or turn audio off.'] },
  // ── время и обрезка
  { re: /Output file is empty|Nothing was written into output file|received no packets/i,
    ru: ['Не получилось ни одного кадра — чаще всего обрезка по времени выходит за конец ролика.', 'Проверьте «Начало» и «Конец» на таймлайне; нажмите «Сбросить обрезку» и попробуйте снова.'],
    en: ['No frames were produced — most often the time trim goes past the end of the clip.', 'Check Start and End on the timeline; reset the trim and try again.'] },
  { re: /Non-monoton(ous|ic) DTS|Too many packets buffered|timestamps are unset|invalid dropping|Application provided invalid, non monotonically increasing dts/i,
    ru: ['В исходнике сбиты метки времени кадров (часто у записей с экрана, камер и стримов).', 'Попробуйте контейнер .mkv или поставьте «Частота кадров» вручную (например, 25 или 30).'],
    en: ['The source has broken frame timestamps (common in screen, camera and stream recordings).', 'Try the .mkv container or set the frame rate manually (e.g. 25 or 30).'] },
  // ── кодировщик
  { re: /Unknown encoder|Encoder .* not found|Requested encoder .* not available/i,
    ru: ['В этой сборке нет нужного кодировщика.', 'Выберите другой вариант кодека; если пользуетесь своим ffmpeg — верните встроенный (⚙).'],
    en: ['This build has no such encoder.', 'Choose another codec variant; if you use your own ffmpeg, switch back to the built-in one (⚙).'] },
  { re: /Error while opening encoder|Error initializing output stream|maybe incorrect parameters such as bit_rate, rate, width or height/i,
    ru: ['Кодировщик не принял настройки (размер, частоту кадров или битрейт).', 'Нажмите «Вернуть „как у исходника“» в настройках и попробуйте снова; затем меняйте настройки по одной.'],
    en: ['The encoder rejected the settings (size, frame rate or bitrate).', 'Press “Back to ‘as source’” in the settings and try again; then change settings one at a time.'] },
];

// «Invalid argument» сам по себе ничего не говорит — уточняем по тому, кто кодировал
function invalidArg(ctx) {
  if (ctx.hw && GPU.test(ctx.hw)) {
    const big = ctx.W > 4096 || ctx.H > 4096;
    return {
      ru: [big ? `Видеокарта не приняла кадр ${ctx.W} × ${ctx.H} — он больше её предела.` : 'Видеокарта не приняла эти настройки кодирования.',
        big ? 'Переключите на CPU — процессор кодирует такой размер. Или уменьшите кадр (H.264 на видеокарте — обычно до 4096 по ширине).' : 'Переключите на CPU или верните «как у исходника».'],
      en: [big ? `The GPU rejected the ${ctx.W} × ${ctx.H} frame — it is over its limit.` : 'The GPU rejected these encoding settings.',
        big ? 'Switch to CPU — the processor encodes this size. Or make the frame smaller (H.264 on a GPU is usually up to 4096 wide).' : 'Switch to CPU or go back to “as source”.'],
    };
  }
  return {
    ru: ['Кодировщик не принял настройки.', 'Нажмите «Вернуть „как у исходника“» и попробуйте снова; затем меняйте настройки по одной.'],
    en: ['The encoder rejected the settings.', 'Press “Back to ‘as source’” and try again; then change settings one at a time.'],
  };
}

/** → { ru: {title, hint}, en: {title, hint}, raw } */
function explainError(raw, ctx = {}) {
  const text = String(raw || '');
  let hit = null;
  // 1) точные правила видеокарты и диска; 2) «Invalid argument» у видеокарты; 3) остальное
  const first = RULES.filter((r) => r.pri);
  for (const r of first) if (r.re.test(text)) { hit = { ru: r.ru, en: r.en }; break; }
  if (!hit && ctx.hw && GPU.test(ctx.hw) && /Invalid argument|Generic error|Error while opening encoder/i.test(text)) hit = invalidArg(ctx);
  if (!hit) for (const r of RULES) if (!r.pri && r.re.test(text)) { hit = { ru: r.ru, en: r.en }; break; }
  if (!hit && /Invalid argument/i.test(text)) hit = invalidArg(ctx);
  // уже понятное сообщение самой программы (по-русски) — оставляем как есть
  if (!hit && /[А-Яа-яЁё]/.test(text) && text.length < 300) hit = { ru: [text.split('\n')[0], ''], en: [text.split('\n')[0], ''] };
  if (!hit) hit = {
    ru: ['Конвертация не удалась.', 'Попробуйте «Вернуть „как у исходника“» и запустите снова. Если не поможет — откройте «Подробности» и пришлите текст разработчику.'],
    en: ['The conversion failed.', 'Try “Back to ‘as source’” and run again. If that does not help, open Details and send the text to the developer.'],
  };
  // строка-суть из сырого текста (для «Подробностей» — первой)
  const lines = text.split('\n').map((x) => x.trim()).filter((x) => x && !/^Conversion failed|^frame=|^size=/i.test(x));
  const errs = lines.filter((x) => /error|invalid|unknown|cannot|failed|not supported|unsupported|denied|no such|allocate/i.test(x));
  const specific = errs.filter((x) => !/^Error while filtering|Error submitting|Error while opening encoder - maybe|Nothing was written|Output file is empty|Terminating thread/i.test(x));
  const key = (specific[0] || errs.pop() || lines.pop() || '').replace(/^\[[^\]]+\]\s*/, '');
  return { ru: { title: hit.ru[0], hint: hit.ru[1] }, en: { title: hit.en[0], hint: hit.en[1] }, key, raw: text.slice(-4000) };
}

module.exports = { explainError };
