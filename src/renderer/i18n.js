'use strict';
/* VLP — язык интерфейса (RU / ENG).
   Интерфейс пишется по-русски; в режиме ENG этот модуль на лету подменяет надписи, подсказки и
   плейсхолдеры по словарю (точные фразы, шаблоны с числами, приставки). Оригинал запоминается, поэтому
   обратно на RU переключается мгновенно. Инструкция на английском — отдельным текстом (app.js, HELP_EN). */
(function (root) {
  const KEY = 'konv.lang';
  let lang = 'ru';
  try { lang = JSON.parse(localStorage.getItem(KEY) || '"ru"') === 'en' ? 'en' : 'ru'; } catch { /* */ }

  const pl = (n, one, many) => (+n === 1 ? one : many);

  // ── точные фразы
  const EN = {
    // единицы и общие
    'Отмена': 'Cancel', 'Сохранить': 'Save', 'Сохранить…': 'Save…', 'Открыть…': 'Open…', 'Удалить': 'Delete', 'Закрыть': 'Close', 'Готово': 'Done',
    'Очистить': 'Clear', '+ Добавить': '+ Add', 'Убрать': 'Remove', 'Сбросить': 'Reset', 'Заменить': 'Replace', 'Позже': 'Later', 'Обновить': 'Update',
    'есть': 'yes', 'нет': 'no', 'авто': 'auto', 'Авто': 'Auto', 'ВКЛ': 'ON', 'ВЫКЛ': 'OFF', 'выключен': 'off', 'доступен': 'available', 'недоступен': 'unavailable',
    'Начало': 'In', 'Конец': 'Out', 'Перейти': 'Go to', 'предпросмотр': 'preview', 'Видео': 'Video', 'Звук': 'Audio', 'Размер': 'Size',
    // вкладки и шапка
    'Конвертация': 'Convert', 'Из картинок': 'From Images', 'Склейка': 'Merge', 'Очередь': 'Queue', 'Плеер': 'Player', 'Инструкция': 'Manual',
    'Видеовыход: выкл': 'Video Out: off', 'Настройки программы': 'Settings', 'Видеовыход': 'Video Out',
    'Вывод картинки на второй дисплей / проектор / LED-процессор': 'Output to a second display / projector / LED processor',
    'Описание программы, возможности и как пользоваться': 'Program description, features and how to use it',
    'Версия — нажмите, чтобы проверить обновления': 'Version — click to check for updates',
    // список
    'Файлы': 'Files', 'Картинки': 'Images', 'Ролики для склейки': 'Clips to Merge', 'Плейлисты': 'Playlists',
    '+ Картинки': '+ Images', 'Сортировать по имени': 'Sort by name', 'А→Я': 'A→Z', 'Обратный порядок': 'Reverse order',
    'Очистить открытый плейлист': 'Clear the open playlist', 'Очистить список': 'Clear list',
    'Перетащите сюда PNG / JPG или папку с кадрами': 'Drop PNG / JPG files or a folder of frames here',
    'Перетащите сюда видео': 'Drop video here', 'Перетащите файлы в окно': 'Drop files into the window',
    'Перетащите сюда видео, картинки или папку': 'Drop video, images or a folder here', '· или «+ Добавить» слева': '· or use “+ Add” on the left',
    'Отпустите, чтобы добавить': 'Release to add', 'Готовлю просмотр…': 'Preparing preview…',
    'Длительность, с:': 'Duration, s:', 'Читаю…': 'Reading…', 'Конвертировать этот файл': 'Convert this file', 'Не видео': 'Not a video',
    '▶ Предпросмотр': '▶ Preview', 'В очередь': 'Add to Queue', 'Склеить в один': 'Merge into One',
    'Видео в режиме «Из картинок» не добавляются — перейдите в «Конвертацию» или «Склейку».': 'Videos cannot be added in “From Images” mode — switch to “Convert” or “Merge”.',
    'Картинки добавлены в режим «Из картинок»': 'Images added to “From Images” mode',
    'Много картинок. Если это кадры анимации — включите режим «Секвенция кадров».': 'Many images. If these are animation frames, turn on “Image Sequence” mode.',
    'Этот файл не воспроизводится': 'This file cannot be played', 'Не удалось прочитать файл: ': 'Could not read file: ',
    'В ЭФИРЕ': 'ON AIR', '▶ В ЭФИРЕ': '▶ ON AIR',
    // цвета
    'Чёрный': 'Black', 'Белый': 'White', 'Прозрачный': 'Transparent', 'Свой цвет': 'Custom color',
    // настройки конвертации
    'Вернуть заводские настройки: кодек, качество, размер, обрезку кадра, частоту, скорость, звук': 'Restore defaults: codec, quality, size, crop, frame rate, speed, audio',
    'Настройки сброшены': 'Settings reset', 'Сбросить настройки конвертирования?': 'Reset conversion settings?',
    'Кодек, формат, качество, размер, обрезка кадра, частота, скорость и звук вернутся к заводским. Папка сохранения и обрезка по времени останутся.': 'Codec, format, quality, size, crop, frame rate, speed and audio return to defaults. The output folder and the In/Out trim are kept.',
    'Настройки всех файлов сброшены': 'Settings reset for all files', 'У всех файлов': 'All files', 'Только у этого': 'This file only',
    '↺ Сбросить настройки': '↺ Reset Settings', 'Настройки конвертации': 'Conversion Settings', 'Добавьте файлы слева или перетащите их в окно': 'Add files on the left or drop them into the window',
    'Настройки применены ко всем файлам': 'Settings applied to all files', 'Применить ко всем': 'Apply to All',
    'Видео из картинок': 'Video from Images', 'Склейка роликов в один': 'Merge Clips into One',
    'Порядок — перетаскиванием в списке. Каждый ролик можно обрезать на таймлайне.': 'Drag in the list to reorder. Each clip can be trimmed on the timeline.',
    '— выбрать пресет —': '— choose a preset —', 'Встроенные': 'Built-in', 'Мои пресеты': 'My presets', 'Пресеты': 'Presets',
    'Сохранить текущие настройки как пресет': 'Save current settings as a preset', 'Название пресета': 'Preset name', 'Удалить свой пресет…': 'Delete my preset…',
    'Кодек': 'Codec', 'Формат': 'Format', 'Контейнер (тип файла)': 'Container (file type)', 'Качество': 'Quality',
    'Битрейт, Мбит/с': 'Bitrate, Mbps', 'Режим': 'Mode', 'Переменный (VBR)': 'Variable (VBR)', 'Постоянный (CBR)': 'Constant (CBR)',
    'Скорость кодирования': 'Encoding speed', 'Чанки HAP (для быстрого чтения 4K)': 'HAP chunks (faster 4K decoding)',
    'Прозрачность исходника сохранится. Если у исходника нет альфы — поля при вписывании станут прозрачными.': 'Source transparency is preserved. If the source has no alpha, letterbox areas become transparent.',
    'H.265 с альфой кодирует только видеочип Apple — доступно на Mac.': 'H.265 with alpha is encoded only by the Apple media engine — available on Mac.',
    'В этой сборке ffmpeg нет HAP (нужна библиотека snappy).': 'This ffmpeg build has no HAP (the snappy library is required).',
    'В этой сборке ffmpeg нет кодировщика DXV (нужен ffmpeg 7.0 или новее).': 'This ffmpeg build has no DXV encoder (ffmpeg 7.0 or newer is required).',
    ' — нет в ffmpeg': ' — not in ffmpeg', ' (недоступно)': ' (unavailable)',
    'Как в исходнике': 'Same as source', 'Стандартный размер': 'Standard size', 'Свой размер': 'Custom size', 'В процентах': 'Percentage',
    'Ширина': 'Width', 'Высота': 'Height', 'Сохранять пропорции исходника': 'Keep source aspect ratio',
    'Вписывание': 'Fit', 'Вписать (поля)': 'Fit (letterbox)', 'Заполнить (обрезать)': 'Fill (crop)', 'Растянуть': 'Stretch', 'Цвет полей': 'Letterbox color',
    'Алгоритм масштабирования': 'Scaling algorithm', 'Lanczos — самый чёткий': 'Lanczos — sharpest', 'Bicubic — мягкий': 'Bicubic — soft', 'Bilinear — быстрый': 'Bilinear — fast',
    'Nearest — пиксели без размытия (LED)': 'Nearest — hard pixels (LED)', 'На выходе: ': 'Output: ',
    'Частота кадров': 'Frame rate', 'Скорость': 'Speed', 'Обычная ×1': 'Normal ×1', 'Замедление ×': 'Slow down ×', 'Ускорение ×': 'Speed up ×',
    'Авто — дорисовка кадров': 'Auto — frame interpolation', 'Дорисовка кадров (плавный слоу-мо)': 'Frame interpolation (smooth slow motion)',
    'Смешивание кадров': 'Frame blending', 'Повтор кадров (рывками)': 'Frame repeat (choppy)', 'Авто — размытие движения': 'Auto — motion blur',
    'Размытие движения (motion blur)': 'Motion blur', 'Пропуск кадров': 'Frame drop',
    'Программа рассчитывает движение и дорисовывает недостающие кадры — замедление плавное, без рывков, как Twixtor / «Оптический поток». Считается в разы дольше.': 'Motion is estimated and the missing frames are synthesized — smooth slow motion without stutter, like Twixtor / Optical Flow. Rendering takes several times longer.',
    'Соседние кадры плавно перетекают друг в друга. Быстро, мягче повтора.': 'Adjacent frames are cross-blended. Fast, smoother than repeating.',
    'Каждый кадр просто повторяется — видны рывки. Самый быстрый способ.': 'Each frame is simply repeated — motion is choppy. The fastest method.',
    'Лишние кадры выбрасываются. Быстро, движение может дёргаться.': 'Extra frames are dropped. Fast; motion may stutter.',
    'Пропущенные кадры смешиваются в шлейф, как у камеры с длинной выдержкой — ускорение выглядит естественно.': 'Skipped frames are blended into a trail, like a long camera shutter — speed-ups look natural.',
    'Как замедлять': 'Slow-down method', 'Как ускорять': 'Speed-up method', 'Звук при смене скорости': 'Audio on speed change',
    'Сохранять тон': 'Keep pitch', 'Как плёнка': 'Tape-style',
    'Звук станет ниже и медленнее, как замедленная плёнка.': 'Audio gets lower and slower, like slowed-down tape.',
    'Звук станет выше, как ускоренная плёнка.': 'Audio gets higher, like sped-up tape.',
    'Голос и музыка звучат в своей тональности, меняется только темп.': 'Voice and music keep their pitch; only the tempo changes.',
    'Кадры повторяются или выбрасываются. Быстро, но движение плавнее не станет.': 'Frames are repeated or dropped. Fast, but motion does not get smoother.',
    'Соседние кадры плавно смешиваются — мягче, чем повтор, почти так же быстро.': 'Adjacent frames are blended — smoother than repeating, almost as fast.',
    'Полный перерендер: программа рассчитывает движение и рисует новые промежуточные кадры (как Twixtor / «Оптический поток»). Плавно, но в разы дольше.': 'Full re-render: motion is estimated and new in-between frames are drawn (like Twixtor / Optical Flow). Smooth, but several times slower.',
    'Как менять частоту кадров': 'Frame rate conversion', 'Повтор / пропуск кадров (быстро)': 'Repeat / drop frames (fast)',
    'Интерполяция движения — новые кадры': 'Motion interpolation — new frames', 'Конформ — все кадры, меняется скорость': 'Conform — all frames kept, speed changes',
    'Поворот': 'Rotation', 'Отразить ⇋': 'Flip ⇋', 'Отразить ⇵': 'Flip ⇵', 'Реверс ⏪': 'Reverse ⏪', 'Проиграть задом наперёд': 'Play backwards',
    'Обрезка включена — нажмите, чтобы выключить (C)': 'Crop is on — click to turn off (C)',
    'Включить обрезку кадра: числами или мышкой рамкой на кадре (C)': 'Turn on frame crop: by numbers or by dragging a box on the frame (C)',
    'Обрезка кадра, px': 'Frame crop, px', 'Убрать обрезку': 'Remove crop', 'Обрезка выключена — нажмите ✂, чтобы включить': 'Crop is off — click ✂ to turn it on',
    'Сверху': 'Top', 'Слева': 'Left', 'Справа': 'Right', 'Снизу': 'Bottom', 'После обрезки': 'After crop', 'Новый размер': 'New size',
    'Растянуть до исходного': 'Stretch to source size', 'Появление из чёрного, с': 'Fade in from black, s', 'Уход в чёрный, с': 'Fade out to black, s',
    'Кадр и время': 'Frame & Time', 'Начало и конец': 'Fade In / Out', 'Появление, с': 'Fade in, s', 'Уход, с': 'Fade out, s',
    'В этом файле звука нет.': 'This file has no audio.', '44.1 кГц': '44.1 kHz', '48 кГц': '48 kHz', '96 кГц': '96 kHz', '16 бит': '16-bit', '24 бит': '24-bit',
    'Битрейт звука': 'Audio bitrate', 'Каналы': 'Channels', 'Стерео': 'Stereo', 'Моно': 'Mono', 'Громкость, дБ': 'Volume, dB',
    'Звук без сжатия (PCM) — как в Alley.': 'Uncompressed audio (PCM) — same as Alley.', 'Звук Opus (для WebM).': 'Opus audio (for WebM).', 'Звук AAC.': 'AAC audio.',
    'Исходник ': 'Source ', ' → после обрезки ': ' → after crop ', ' → на выходе ': ' → output ',
    'обрезано слишком много': 'too much cropped', 'размер задан в разделе «Размер» — растягивание до исходного не применяется': 'size is set in the “Size” section — stretching to source is not applied',
    'пропорции картинки изменятся (растяжение)': 'the picture aspect ratio will change (stretching)',
    'Рядом с исходником': 'Next to the source', 'Рядом с первым файлом': 'Next to the first file', 'Выбрать папку…': 'Choose folder…',
    'Сохранение': 'Output', 'Куда сохранять': 'Save to', 'Кадры будут сохранены в отдельную папку.': 'Frames will be saved to a separate folder.',
    'Если такой файл уже есть — к имени добавится номер, старый файл не перезапишется.': 'If the file already exists, a number is appended to the name; the old file is not overwritten.',
    // из картинок / склейка
    'Секвенция кадров': 'Image Sequence', 'Слайдшоу': 'Slideshow',
    'Каждая картинка = один кадр (кадры из After Effects, Blender, Cinema 4D).': 'Each image = one frame (frames from After Effects, Blender, Cinema 4D).',
    'Каждая картинка показывается заданное время.': 'Each image is shown for the set duration.', 'Длительность картинки, с': 'Image duration, s',
    'Переход (Transition)': 'Transition', 'Тип': 'Type', 'Длительность, с': 'Duration, s',
    'Переход длиннее половины картинки — он будет укорочен автоматически.': 'The transition is longer than half an image — it will be shortened automatically.',
    'Размер видео': 'Video size', 'Вписывание картинок': 'Image fit', 'Вписать': 'Fit', 'Заполнить': 'Fill', 'Фон': 'Background',
    'Прозрачный фон сохранится только в формате с альфой (ProRes 4444 + Alpha, HAP Alpha, VP9 Alpha, PNG RGBA…). Сейчас будет чёрный.': 'A transparent background is kept only in a format with alpha (ProRes 4444 + Alpha, HAP Alpha, VP9 Alpha, PNG RGBA…). It will be black now.',
    'Масштабирование': 'Scaling', 'Lanczos — чётко': 'Lanczos — sharp', 'Bicubic — мягко': 'Bicubic — soft', 'Nearest — пиксель-арт / LED': 'Nearest — pixel art / LED',
    'Появление в начале, с': 'Fade in at start, s', 'Уход в конце, с': 'Fade out at end, s', '+ Добавить музыку': '+ Add music', 'без звука': 'no audio',
    'Повторять музыку, если она короче видео': 'Loop music if shorter than the video', 'Нарастание, с': 'Fade in, s', 'Затухание, с': 'Fade out, s',
    'Картинки и переходы': 'Images & Transitions', 'Музыка': 'Music', 'Размер итогового видео': 'Output video size', 'Как у первого ролика': 'Same as first clip',
    'Если размеры роликов разные': 'If clip sizes differ', 'Переход между роликами': 'Transition between clips', 'ВЫКЛ (встык)': 'OFF (hard cut)',
    // таймлайн и транспорт
    'Вернуть этот кусок': 'Restore this segment', '⇤ Начало': '⇤ In', 'Конец ⇥': 'Out ⇥', '✂ Вырезать A–B': '✂ Cut A–B', '✂ Обрезка кадра': '✂ Crop Frame',
    'Поставьте метки: A — где начинается лишний кусок, B — где он заканчивается. Потом «✂ Вырезать».': 'Set marks: A where the unwanted segment starts, B where it ends. Then “✂ Cut”.',
    '  ·  тяните углы или нарисуйте рамку': '  ·  drag the corners or draw a box',
    'Обрезка кадра мышкой, как в Photoshop: тяните углы и стороны рамки, двигайте её или нарисуйте новую на кадре': 'Crop the frame with the mouse, like in Photoshop: drag the corners and sides, move the box or draw a new one on the frame',
    'Большой просмотр (двойной клик по картинке, F)': 'Large view (double-click the picture, F)', 'Начало (I)': 'In (I)', 'Конец (O)': 'Out (O)',
    'Кадр назад (←)': 'Previous frame (←)', 'Кадр вперёд (→)': 'Next frame (→)', 'Стоп — остановить и вернуть в начало (S); в плеере выход гаснет': 'Stop — stop and return to start (S); in the player the output goes black',
    'Начало ролика = текущая позиция (I)': 'Set In at current position (I)', 'Конец ролика = текущая позиция (O)': 'Set Out at current position (O)',
    'Метка A — начало вырезаемого куска (A)': 'Mark A — start of the segment to cut (A)', 'Метка B — конец вырезаемого куска (B)': 'Mark B — end of the segment to cut (B)',
    'Вырезать кусок A–B из середины (X)': 'Cut segment A–B out of the middle (X)', 'Сбросить обрезку': 'Reset trim', 'Скорость воспроизведения': 'Playback speed',
    'Громкость просмотра': 'Preview volume', 'Звук вкл/выкл': 'Mute / unmute', 'Во весь экран (Alt+Enter), выход — Esc': 'Full screen (Alt+Enter), exit — Esc',
    'Одновременно:': 'Parallel jobs:', 'Убрать готовые': 'Remove Finished', '1 — по очереди': '1 — one at a time',
    // видеовыход и NDI
    'Выход: ': 'Output: ', 'Сейчас вывод сюда. Нажмите, чтобы выключить': 'Output is here now. Click to turn off', 'Вывести сюда во весь экран': 'Output here full screen',
    ' (основной)': ' (main)', 'здесь окно программы': 'program window is here', 'ВЫХОД': 'OUTPUT',
    'Подключите второй монитор, проектор или LED-процессор (HDMI / DP) — он сразу появится в этом списке.': 'Connect a second monitor, projector or LED processor (HDMI / DP) — it will appear in this list right away.',
    'Картинка на экране': 'Picture on screen', 'Точно': 'Exact', 'Ш': 'W', 'В': 'H', 'Позиция от левого верхнего угла': 'Position from the top-left corner',
    'Во весь экран': 'Full screen', '■ Убрать чёрный': '■ Remove Black', '■ Затемнить': '■ Black Out', 'Тестовая таблица': 'Test Pattern',
    'Ctrl+Shift+D (⌘+Shift+D на Mac) — работает, даже если выход закрыл программу': 'Ctrl+Shift+D (⌘+Shift+D on Mac) — works even if the output covers the program',
    'Выключить экран · Ctrl+Shift+D': 'Turn Off Display · Ctrl+Shift+D',
    'Если выход закрыл программу — Ctrl+Shift+D (⌘+Shift+D на Mac) или Esc выключит его.': 'If the output covers the program, Ctrl+Shift+D (⌘+Shift+D on Mac) or Esc turns it off.',
    'NDI — вывод в сеть': 'NDI — network output', 'NDI недоступен': 'NDI unavailable', '■ Выключить NDI': '■ Turn Off NDI', '▶ Включить NDI': '▶ Turn On NDI',
    'Имя источника': 'Source name', 'Разрешение': 'Resolution', 'Своё…': 'Custom…', 'Ширина, px': 'Width, px', 'Высота, px': 'Height, px', 'Кадров/с': 'Frames/s',
    'Звук идёт в NDI вместе с картинкой. Источник виден в Resolume, vMix, OBS, NDI Studio Monitor в этой же сети.': 'Audio is sent over NDI together with the picture. The source is visible in Resolume, vMix, OBS and NDI Studio Monitor on the same network.',
    'Не удалось открыть выход': 'Could not open the output', 'Вывести на этот же экран?': 'Output to this same display?',
    'Окно выхода закроет программу целиком. Погасить выход: Ctrl+Shift+D (⌘+Shift+D на Mac) или Esc.': 'The output window will cover the whole program. To turn it off: Ctrl+Shift+D (⌘+Shift+D on Mac) or Esc.',
    'Вывести': 'Output', 'Подключён дисплей: ': 'Display connected: ', 'Отключён дисплей: ': 'Display disconnected: ', 'Выход выключен (Ctrl+Shift+D)': 'Output turned off (Ctrl+Shift+D)',
    'выход на экран': 'display output',
    // плеер и плейлисты
    'Плейлист 1': 'Playlist 1', 'Название плейлиста': 'Playlist name', 'Закрыть плейлист': 'Close Playlist', 'Двойной клик — переименовать': 'Double-click to rename',
    'Сейчас в эфире': 'On air now', 'Новый плейлист': 'New playlist', '+ Плейлист': '+ Playlist', 'Плейлист пуст — нечего сохранять': 'The playlist is empty — nothing to save',
    'Плейлист сохранён: ': 'Playlist saved: ', 'Не удалось открыть плейлист': 'Could not open the playlist', 'Плейлист': 'Playlist',
    'Пуск / пауза (пробел)': 'Play / pause (Space)', 'Двойной клик по ролику — запустить': 'Double-click a clip to play it', 'Предыдущий ролик (P)': 'Previous clip (P)',
    'Стоп — остановить, в начало, выход гаснет (S)': 'Stop — stop, return to start, output goes black (S)', 'Следующий ролик (N)': 'Next clip (N)',
    'Повтор': 'Repeat', 'Без повтора': 'No repeat', 'Повтор ролика': 'Repeat clip', 'Повтор плейлиста': 'Repeat playlist', 'После ролика': 'After clip',
    'Следующий': 'Next', 'Стоп': 'Stop', 'Пауза между, с': 'Gap between, s',
    'Сохранить открытый плейлист в файл .m3u8 (откроется и в VLC)': 'Save the open playlist to an .m3u8 file (also opens in VLC)',
    'Открыть плейлист из файла .m3u8 / .m3u — новой вкладкой': 'Open a playlist from an .m3u8 / .m3u file — as a new tab',
    'Выход': 'Output', 'Выход включён…': 'Output on…', 'Экран / NDI…': 'Display / NDI…', 'Звук вкл/выкл (M)': 'Mute / unmute (M)',
    // очередь
    'Очередь завершена': 'Queue finished',
    'Очередь пуста. Добавьте файлы в «Конвертации», «Из картинок» или «Склейке» и нажмите «В очередь».': 'The queue is empty. Add files in “Convert”, “From Images” or “Merge” and click “Add to Queue”.',
    ' · очередь на паузе': ' · queue paused', '⏸ Пауза очереди': '⏸ Pause Queue', '▶ Продолжить': '▶ Resume', 'Ждёт': 'Waiting', 'В работе': 'Running',
    'Ошибка': 'Error', 'Остановлено': 'Stopped', 'Двойной клик — показать файл в папке': 'Double-click to show the file in its folder', 'запуск…': 'starting…',
    'Остановить': 'Stop', 'Убрать из очереди': 'Remove from queue', 'Повторить': 'Retry',
    'Собираю предпросмотр…': 'Building preview…', 'Предпросмотр не получился: ': 'Preview failed: ', 'Предпросмотр слайдшоу': 'Slideshow preview',
    'Собираю предпросмотр склейки…': 'Building merge preview…', 'Предпросмотр склейки': 'Merge preview',
    // обновления и настройки
    'нет связи с GitHub (': 'no connection to GitHub (', 'выпусков пока нет': 'no releases yet', 'GitHub ответил ': 'GitHub responded ',
    'Откроется страница выпуска на GitHub.': 'The release page on GitHub will open.',
    'Новая версия скачается и откроется — перетащите VLP в «Программы».': 'The new version will download and open — drag VLP to Applications.',
    'VLP скачает новую версию, установит её и перезапустится.': 'VLP will download the new version, install it and restart.',
    'Проверяю обновления…': 'Checking for updates…', 'Не удалось проверить обновления: ': 'Could not check for updates: ',
    'Скачайте её со страницы выпуска:': 'Download it from the release page:', 'Скачиваю…': 'Downloading…', 'Открыт DMG — перетащите в «Программы»': 'DMG opened — drag to Applications',
    'Новая версия открыта в Finder — перетащите её в «Программы» с заменой.': 'The new version is open in Finder — drag it to Applications and replace.',
    'Нет прав на папку программы — новая версия открыта в Проводнике, скопируйте её на место старой.': 'No write access to the program folder — the new version is open in Explorer; copy it over the old one.',
    'Устанавливаю, VLP перезапустится…': 'Installing, VLP will restart…', 'Обновление не удалось: ': 'Update failed: ',
    'Настройки': 'Settings', 'Видеокарта для H.264/H.265: ': 'GPU for H.264/H.265: ', 'не найдена (кодирование процессором)': 'not found (CPU encoding)',
    'Папка, где лежит ffmpeg': 'Folder containing ffmpeg', 'ffmpeg подключён: ': 'ffmpeg connected: ', 'Указать свой ffmpeg…': 'Use custom ffmpeg…',
    '⟳ Проверить обновления': '⟳ Check for Updates', 'Используется встроенный ffmpeg': 'Using the built-in ffmpeg', 'Встроенный ffmpeg': 'Built-in ffmpeg',
    'Кодеки в этой сборке': 'Codecs in this build', 'Горячие клавиши': 'Keyboard Shortcuts', 'Язык интерфейса': 'Interface language',
    'C — обрезка кадра мышкой (вкл/выкл)\nПробел — пуск/пауза     ← → — кадр     Shift+← → — секунда\nI / O — начало / конец ролика\nA / B — метки куска     X — вырезать кусок A–B\nF или двойной клик — большой просмотр     Esc — обратно\nF11 — окно во весь экран     Delete — убрать файл из списка\nПлеер: Enter — пуск выбранного, N / P — следующий / предыдущий':
      'C — crop frame with the mouse (on/off)\nSpace — play/pause     ← → — frame     Shift+← → — second\nI / O — clip In / Out\nA / B — segment marks     X — cut segment A–B\nF or double-click — large view     Esc — back\nF11 — full-screen window     Delete — remove file from list\nPlayer: Enter — play selected, N / P — next / previous',
    'Не найден ffmpeg': 'ffmpeg not found',
    'Обычно ffmpeg встроен в программу. Если вы запускаете из исходников — положите ffmpeg в папку vendor/ffmpeg или укажите их через ⚙.': 'ffmpeg is normally built in. If you run from source, put ffmpeg into vendor/ffmpeg or point to it via ⚙.',
    // справка (меню)
    'О программе': 'About', 'Быстрый старт': 'Quick Start', 'Кодеки и форматы': 'Codecs & Formats', 'Видеовыход и NDI': 'Video Out & NDI', 'Обновления': 'Updates',
    // каталог движка
    'Монтаж': 'Editing', 'Веб и плееры': 'Web & players', 'High Profile (лучшее качество)': 'High Profile (best quality)', 'Main Profile (ТВ, старые плееры)': 'Main Profile (TV, older players)',
    'Baseline (максимальная совместимость)': 'Baseline (maximum compatibility)', 'Main (8 бит)': 'Main (8-bit)', 'Main 10 (10 бит)': 'Main 10 (10-bit)',
    'С альфой (Apple, только на Mac)': 'With alpha (Apple, Mac only)', 'Без альфы': 'No alpha', 'С альфой': 'With alpha', '8 бит': '8-bit', '10 бит': '10-bit',
    'Без потерь': 'Lossless', 'Без альфы (RGB)': 'No alpha (RGB)', 'С альфой (RGBA)': 'With alpha (RGBA)', 'PNG — последовательность кадров': 'PNG — image sequence',
    'GIF анимация': 'GIF animation', '256 цветов': '256 colors', 'Максимальное': 'Maximum', 'Высокое': 'High', 'Нормальное': 'Normal', 'Низкое (маленький файл)': 'Low (small file)',
    'Своё (CRF)': 'Custom (CRF)', 'По битрейту (Мбит/с)': 'By bitrate (Mbps)', 'Очень медленно (лучше сжатие)': 'Very slow (better compression)', 'Медленно': 'Slow',
    'Обычно': 'Medium', 'Быстро': 'Fast', 'Очень быстро': 'Very fast', '1080 × 1920 (вертикальное)': '1080 × 1920 (vertical)', '1080 × 1080 (квадрат)': '1080 × 1080 (square)',
    'Растворение': 'Dissolve', 'Рассыпание': 'Pixel dissolve', 'Через чёрный': 'Through black', 'Через белый': 'Through white', 'Через серое': 'Through gray',
    'Шторка влево': 'Wipe left', 'Шторка вправо': 'Wipe right', 'Шторка вверх': 'Wipe up', 'Шторка вниз': 'Wipe down', 'Сдвиг влево': 'Slide left', 'Сдвиг вправо': 'Slide right',
    'Сдвиг вверх': 'Slide up', 'Сдвиг вниз': 'Slide down', 'Плавно влево': 'Smooth left', 'Плавно вправо': 'Smooth right', 'Наезд слева': 'Cover from left', 'Открытие влево': 'Reveal left',
    'Круг — открытие': 'Circle open', 'Круг — закрытие': 'Circle close', 'Двери вертикально': 'Doors vertical', 'Двери горизонтально': 'Doors horizontal', 'Радар': 'Radial',
    'Диагональ': 'Diagonal', 'Полосы': 'Bars', 'Пикселизация': 'Pixelize', 'Размытие': 'Blur', 'Приближение': 'Zoom in', 'Сжатие': 'Squeeze', 'Дистанция': 'Distance',
    'После обрезки не осталось видео — проверьте начало, конец и вырезки.': 'Nothing is left after trimming — check In, Out and the cuts.',
    'Реверс держит всё видео в памяти — для длинных роликов нужен большой объём ОЗУ.': 'Reverse keeps the whole video in memory — long clips need a lot of RAM.',
    'Дорисовка кадров считает каждый новый кадр — это в разы дольше обычной конвертации.': 'Frame interpolation computes every new frame — several times slower than a normal conversion.',
    'Добавьте картинки.': 'Add images.', 'Добавьте ролики для склейки.': 'Add clips to merge.',
    'MP4 H.264 — высокое качество': 'MP4 H.264 — high quality', 'MP4 H.264 — для соцсетей (8 Мбит)': 'MP4 H.264 — for social media (8 Mbps)',
    'MP4 H.265 — маленький файл': 'MP4 H.265 — small file', 'WebM VP9 с альфой': 'WebM VP9 with alpha', 'PNG-кадры с альфой': 'PNG frames with alpha',
    // ошибки из главного процесса
    'ffmpeg не найден. Укажите папку с ffmpeg в настройках (⚙).': 'ffmpeg not found. Set the ffmpeg folder in Settings (⚙).', 'без сжатия': 'uncompressed',
    'Не удалось запустить ffmpeg: ': 'Could not start ffmpeg: ', 'DXV HQ: не удалось подготовить кадры': 'DXV HQ: could not prepare frames',
    'Hap Q Alpha: не удалось подготовить альфу': 'Hap Q Alpha: could not prepare alpha', 'кадры не записаны': 'frames were not written',
    'Модуль NDI не загрузился: ': 'NDI module failed to load: ', 'NDI не запустился: ': 'NDI failed to start: ', 'нет ответа от GitHub': 'no response from GitHub',
    'слишком много переадресаций': 'too many redirects', 'ответ сервера ': 'server response ', 'файл скачался не целиком': 'the file was not downloaded completely',
    'нет ответа от сервера': 'no response from the server', 'не скачалось: ': 'download failed: ', '; вторая попытка: ': '; second attempt: ',
    'файл повреждён при скачивании (не сошлась контрольная сумма) — попробуйте ещё раз': 'the file was corrupted during download (checksum mismatch) — please try again',
    'в архиве нет программы': 'the archive does not contain the program', 'неверная ссылка обновления': 'invalid update link',
    'Этот экран': 'This display', 'Альфа-канал': 'Alpha channel', 'Прозрачные места ролика или картинки уходят в NDI прозрачными': 'Transparent areas of the clip or image are sent over NDI as transparent',
    'Прозрачность идёт в NDI: Resolume, vMix и OBS получат картинку с альфой.': 'Transparency is sent over NDI: Resolume, vMix and OBS receive the picture with alpha.',
    'Прозрачные места идут в NDI на чёрном.': 'Transparent areas are sent over NDI on black.', 'Повтор в просмотре: ролик крутится по кругу между началом и концом': 'Loop preview: the clip plays in a loop between In and Out',
    'Уровень звука L / R': 'Audio level L / R', 'Нет звуковой дорожки': 'No audio track', 'Длительность клипа, с': 'Clip duration, s',
    'Картинка станет неподвижным видео этой длины. Прозрачность PNG сохранится в кодеке с альфой.': 'The image becomes a still video of this length. PNG transparency is kept in a codec with alpha.', 'тяните углы или нарисуйте рамку': 'drag the corners or draw a box', 'Язык интерфейса / Interface language': 'Interface language / Язык интерфейса',
    // демо
    'встроенный ffmpeg (в веб-демо — имитация)': 'built-in ffmpeg (simulated in the web demo)', 'веб-демо': 'web demo',
    'Веб-демо VLP: экраны настоящие, конвертация имитируется, можно перетащить свои MP4 и PNG': 'VLP web demo: real screens, conversion is simulated, you can drop your own MP4 and PNG files',
    'Веб-версия окна программы. Ролики подставные, конвертация и видеовыход имитируются. Можно перетащить свои MP4/WebM и PNG.': 'Web version of the program window. Clips are placeholders; conversion and video output are simulated. You can drop your own MP4/WebM and PNG files.',
    'Этот файл открывается в программе VLP (в веб-демо — только MP4/WebM)': 'This file opens in the VLP program (the web demo plays MP4/WebM only)',
  };

  // ── шаблоны с подставленными значениями
  Object.assign(EN, {
    'Проект сохранён: ': 'Project saved: ', 'Не удалось сохранить проект: ': 'Could not save the project: ', 'Не удалось открыть проект: ': 'Could not open the project: ', 'Проект: ': 'Project: ', 'Не удалось открыть проект': 'Could not open the project',
    'Звук включён — нажмите, чтобы выключить (как кнопка «Звук» в шапке)': 'Sound is on — click to turn it off (same as the Sound button in the header)',
    'Звук выключен — нажмите, чтобы включить (как кнопка «Звук» в шапке)': 'Sound is off — click to turn it on (same as the Sound button in the header)',
    'Пределы разрешения по кодекам →': 'Resolution limits by codec →', 'Пределы разрешения': 'Resolution Limits',
    'Простой режим': 'Simple mode', ' — всё как у исходника, меняется только кодек; кодирование самое быстрое. Остальное настройте ниже, если нужно.': ' — everything as in the source, only the codec changes; fastest encoding. Adjust the rest below if needed.',
    'Свои настройки': 'Custom settings', 'Вернуть «как у исходника»': 'Back to “as source”',
    'Вернуть простой режим: всё как у исходника (размер, частота, звук), кодек остаётся, кодирование самое быстрое': 'Back to simple mode: everything as in the source (size, frame rate, audio), codec kept, fastest encoding',
    'Чем кодировать': 'Encode with',
    'Авто — по нагрузке': 'Auto — by load',
    'Звук: вкл': 'Sound: on', 'Звук: выкл': 'Sound: off', 'Проект': 'Project',
    'Звук выключен — в зал ничего не идёт. Нажмите, чтобы включить': 'Sound is off — nothing goes to the room. Click to turn it on',
    'Звук включён — идёт в колонки и в NDI. Нажмите, чтобы выключить': 'Sound is on — it goes to the speakers and NDI. Click to turn it off',
    'Проект: сохранить, открыть, сбросить': 'Project: save, open, reset',
    'Сохранить проект': 'Save Project', 'Сохранить как…': 'Save As…', 'Открыть проект…': 'Open Project…', 'Новый проект (сброс)': 'New Project (reset)',
    'Сбросить проект?': 'Reset the project?', 'Сохранить и сбросить': 'Save and Reset', 'Новый проект': 'New project',
    'Все списки во всех разделах (конвертация, из картинок, склейка, плейлисты) очистятся, настройки вернутся к заводским. Файлы на диске не удаляются. Очередь конвертации продолжит работу.':
      'All lists in every section (convert, from images, merge, playlists) will be cleared and settings reset to defaults. Files on disk are not deleted. The conversion queue keeps running.',
    'Проект пуст — нечего сохранять': 'The project is empty — nothing to save', 'Проект сброшен': 'Project reset', 'Проект сохранён и сброшен': 'Project saved and reset',
    'Все': 'All', 'Отметить все файлы / снять отметку со всех': 'Check all files / uncheck all',
    'Только этот файл': 'This file only', 'Применить к отмеченным': 'Apply to Checked',
    'Скопировать настройки этого файла всем отмеченным (если ничего не отмечено — всем)': 'Copy this file\'s settings to all checked files (to all if none are checked)',
    'Изменения сразу применяются ко всем отмеченным файлам — они получают настройки этого файла. Имя и обрезка по времени у каждого свои.':
      'Changes apply to all checked files at once — they get this file\'s settings. Each file keeps its own name and time trim.',
  });
  const PAT = [
    [/^(Файлы|Картинки|Ролики для склейки) \((\d+)\)$/, (m, a, n) => `${EN[a]} (${n})`],
    [/^слева (-?\d+), сверху (-?\d+)$/, 'left $1, top $2'],
    [/^Замедление ×([\d.]+)$/, 'Slow down ×$1'], [/^Ускорение ×([\d.]+)$/, 'Speed up ×$1'],
    [/^В очередь: (\d+) (?:файл|файла|файлов)$/, (m, n) => `Add to Queue: ${n} ${pl(n, 'file', 'files')}`],
    [/^(\d+) (?:картинка|картинки|картинок) · итог (.+)$/, (m, n, t) => `${n} ${pl(n, 'image', 'images')} · total ${t}`],
    [/^(\d+) (?:ролик|ролика|роликов) · итог ≈ (.+)$/, (m, n, t) => `${n} ${pl(n, 'clip', 'clips')} · total ≈ ${t}`],
    [/^вырезок: (\d+)$/, 'cuts: $1'],
    [/^Отмечено файлов: (\d+)$/, 'Checked files: $1'], [/^Все отмеченные · (\d+)$/, 'All checked · $1'],
    [/^Настройки применены: (\d+) (?:файл|файлов)$/, (m, n) => `Settings applied: ${n} ${pl(n, 'file', 'files')}`],
    [/^Открыт проект «(.+)»(?:, не найдено файлов: (\d+))?$/, (m, a, n) => `Project «${a}» opened` + (n ? `, files not found: ${n}` : '')],
    [/^Проект «(.+)»$/, 'Project «$1»'],
    [/^CRF: (\d+) \(меньше — лучше качество, больше файл\)$/, 'CRF: $1 (lower = better quality, larger file)'],
    [/^Кодировать видеокартой \((.+)\) — в разы быстрее$/, 'Encode on the GPU ($1) — several times faster'],
    [/^Масштаб: (.+)$/, 'Scale: $1'],
    [/^Все кадры остаются, меняется скорость: (.+?) → (.+?) к\/с(?: — ролик станет (короче|длиннее) в ([\d.]+) раза)?, звук подстроится\. Для кино: 25 ↔ 24\.$/,
      (m, a, b, d, k) => `All frames are kept, playback speed changes: ${a === 'исходные' ? 'source' : a} → ${b} fps${d ? ` — the clip becomes ${d === 'короче' ? 'shorter' : 'longer'} by ×${k}` : ''}; audio is adjusted. For film: 25 ↔ 24.`],
    [/^подогнано до кратности (\d+)$/, 'adjusted to a multiple of $1'],
    [/^Размер подогнан до (.+) \(кодеку нужна кратность (\d+)\)\.$/, 'Size adjusted to $1 (the codec needs a multiple of $2).'],
    [/^Ролик (\d+): после обрезки ничего не осталось\.$/, 'Clip $1: nothing is left after trimming.'],
    [/^Вырезано (.+) – (.+)$/, 'Cut $1 – $2'],
    [/^ {2}· {2}слева (-?\d+), сверху (-?\d+)$/, '  ·  left $1, top $2'],
    [/^экран (\d+) · (.+)$/, 'display $1 · $2'],
    [/^NDI · (\d+) приём\.$/, 'NDI · $1 recv.'],
    [/^Дисплеи — подключено (\d+)$/, 'Displays — $1 connected'],
    [/^В пикселях экрана(?: \((.+)\))?\. Картинка растягивается точно в этот прямоугольник\.$/, (m, d) => `In display pixels${d ? ` (${d})` : ''}. The picture is stretched exactly into this rectangle.`],
    [/^(.+) · приёмников: (\d+)$/, '$1 · receivers: $2'],
    [/^NDI: подключился приёмник \((\d+)\)$/, 'NDI: receiver connected ($1)'],
    [/^Плейлист (\d+)$/, 'Playlist $1'],
    [/^Закрыть плейлист «(.*)»\?$/, 'Close playlist “$1”?'],
    [/^В нём (\d+) роликов\. Файлы на диске не удаляются\. Сохранённый файл плейлиста можно открыть снова\.$/, (m, n) => `It contains ${n} ${pl(n, 'clip', 'clips')}. Files on disk are not deleted. A saved playlist file can be opened again.`],
    [/^В плейлисте «(.*)» нет роликов$/, 'Playlist “$1” has no clips'],
    [/^Открыт плейлист «(.*)»: (\d+) роликов(?:, не найдено файлов: (\d+))?$/, (m, a, n, k) => `Opened playlist “${a}”: ${n} ${pl(n, 'clip', 'clips')}${k ? `, files not found: ${k}` : ''}`],
    [/^Не поставлены в очередь \(формат недоступен\): (.*)$/, (m, r) => `Not queued (format unavailable): ${tr(r)}`],
    [/^(\d+) картинок · (.+)$/, '$1 images · $2'],
    [/^(\d+) роликов → один · (.+)$/, '$1 clips → one · $2'],
    [/^Добавлено в очередь: (\d+)$/, 'Added to queue: $1'],
    [/^Ошибка: (.*)$/, 'Error: $1'],
    [/^Готово ✓ (.*)$/, 'Done ✓ $1'],
    [/^готово (\d+) из (\d+)(.*)$/, (m, a, b, r) => `done ${a} of ${b}${r ? tr(r) : ''}`],
    [/^(.+) · (.+) · в плеере$/, '$1 · $2 · in player'],
    [/^осталось (.+)$/, '$1 left'],
    [/^Собираю предпросмотр… (\d+)%$/, 'Building preview… $1%'],
    [/^Доступна версия ([\d.]+) — нажмите, чтобы обновить([\s\S]*)$/, 'Version $1 is available — click to update$2'],
    [/^VLP ([\d.]+) — нажмите, чтобы проверить обновления$/, 'VLP $1 — click to check for updates'],
    [/^Доступна версия ([\d.]+)$/, 'Version $1 is available'],
    [/^У вас ([\d.]+)\.$/, 'You have $1.'],
    [/^Сейчас в очереди (\d+) — конвертация остановится, недоделанные файлы удалятся\.$/, 'There are $1 jobs in the queue — conversion will stop and unfinished files will be deleted.'],
    [/^Установлена последняя версия — ([\d.]+)$/, 'You have the latest version — $1'],
    [/^Версия ([\d.]+)$/, 'Version $1'],
    [/^Скачиваю… (\d+)%$/, 'Downloading… $1%'],
    [/^Инструкция · VLP (.+)$/, 'Manual · VLP $1'],
    [/^Авто \((\d+)\)$/, 'Auto ($1)'],
    [/^В этой сборке ffmpeg нет кодировщика (.+)\.$/, 'This ffmpeg build has no $1 encoder.'],
    [/^Не удалось прочитать: (.*)$/, 'Could not read: $1'],
    [/^Музыка: (.*)$/, 'Music: $1'],
    [/^Пресет сохранён: (.*)$/, 'Preset saved: $1'],
    [/^кадр (\d+)$/, 'frame $1'],
    [/^ffmpeg завершился с кодом (.+)$/, 'ffmpeg exited with code $1'],
    [/^кадров меньше, чем нужно \((\d+)\)$/, 'fewer frames than expected ($1)'],
    [/^Дисплей (\d+)$/, 'Display $1'],
    [/^Дисплей (\d+×\d+)$/, 'Display $1'],
    [/^смещение (-?\d+), (-?\d+) · выход (.+)$/, 'offset $1, $2 · output $3'],
    [/^Выход: (.+)$/, (m, r) => 'Output: ' + r.split(' + ').map((x) => tr(x)).join(' + ')],
  ];
  // ── приставки: «Приставка: <текст>» — переводим приставку, остальное отдельно
  const PREFIX = ['Проект сохранён: ', 'Не удалось сохранить проект: ', 'Не удалось открыть проект: ', 'Проект: ', 'Не удалось прочитать файл: ', 'Плейлист сохранён: ', 'Предпросмотр не получился: ', 'Не удалось проверить обновления: ', 'Обновление не удалось: ',
    'ffmpeg подключён: ', 'Видеокарта для H.264/H.265: ', 'Подключён дисплей: ', 'Отключён дисплей: ', 'Не удалось запустить ffmpeg: ', 'Модуль NDI не загрузился: ',
    'NDI не запустился: ', 'не скачалось: ', 'нет связи с GitHub (', 'GitHub ответил ', 'Исходник '];
  // ── кусочки внутри любых строк (единицы измерения и т. п.)
  const FRAG = [
    [/(\d) ГБ/g, '$1 GB'], [/(\d) МБ/g, '$1 MB'], [/(\d) КБ/g, '$1 KB'], [/ к\/с/g, ' fps'], [/ Гц/g, ' Hz'], [/ кГц/g, ' kHz'],
    [/ кбит\/с/g, ' kbps'], [/Мбит\/с/g, 'Mbps'], [/ · масштаб (\d+)%/g, ' · scale $1%'], [/ (\d+) бит/g, ' $1-bit'], [/ — нет в ffmpeg/g, ' — not in ffmpeg'],
    [/ \(недоступно\)/g, ' (unavailable)'], [/ \(основной\)/g, ' (main)'], [/вырезок: (\d+)/g, 'cuts: $1'], [/Этот экран/g, 'This display'], [/Плейлист (\d+)/g, 'Playlist $1'],
  ];
  const CYR = /[А-Яа-яЁё]/;

  function tr(s) {
    if (lang !== 'en' || !s || !CYR.test(s)) return s;
    const lead = s.match(/^\s*/)[0], tail = s.match(/\s*$/)[0], core = s.trim();
    if (!core) return s;
    if (Object.prototype.hasOwnProperty.call(EN, s)) return EN[s];
    if (Object.prototype.hasOwnProperty.call(EN, core)) return lead + EN[core] + tail;
    for (const [re, to] of PAT) if (re.test(core)) return lead + frag(core.replace(re, to)) + tail;
    for (const p of PREFIX) if (core.startsWith(p)) return lead + EN[p] + tr(core.slice(p.length)) + tail;
    // составная строка «часть · часть · часть» — каждую часть отдельно
    if (/\s·\s/.test(core)) return lead + core.split(/(\s+·\s+)/).map((x, i) => (i % 2 ? x : tr(x))).join('') + tail;
    return lead + frag(core) + tail;
  }
  function frag(core) {
    let out = core;
    for (const [re, to] of FRAG) out = out.replace(re, to);
    return out;
  }

  // ── интерфейс: следим за изменениями и переводим
  const ATTRS = ['title', 'placeholder', 'aria-label', 'alt'];
  const SKIP = new Set(['SCRIPT', 'STYLE', 'TEXTAREA']);
  function doText(n) {
    const p = n.parentNode; if (!p || SKIP.has(p.nodeName) || (p.closest && p.closest('[data-no-tr]'))) return;
    const v = n.data;
    if (n.__en !== undefined && v === n.__en) return; // это наш перевод
    if (lang === 'en' && CYR.test(v)) { const t = tr(v); n.__ru = v; if (t !== v) { n.__en = t; n.data = t; } else n.__en = undefined; }
    else { n.__ru = undefined; n.__en = undefined; }
  }
  function doAttr(el, a) {
    const v = el.getAttribute(a); if (v == null) return;
    el.__trA = el.__trA || {};
    const r = el.__trA[a];
    if (r && v === r.en) return;
    if (lang === 'en' && CYR.test(v)) { const t = tr(v); el.__trA[a] = { ru: v, en: t }; if (t !== v) el.setAttribute(a, t); }
    else delete el.__trA[a];
  }
  function walk(node) {
    if (node.nodeType === 3) return doText(node);
    if (node.nodeType !== 1 || SKIP.has(node.nodeName)) return;
    if (node.closest && node.closest('[data-no-tr]')) return;
    for (const a of ATTRS) if (node.hasAttribute(a)) doAttr(node, a);
    const tw = document.createTreeWalker(node, NodeFilter.SHOW_ELEMENT | NodeFilter.SHOW_TEXT);
    let n = tw.nextNode();
    while (n) { if (n.nodeType === 3) doText(n); else { for (const a of ATTRS) if (n.hasAttribute(a)) doAttr(n, a); } n = tw.nextNode(); }
  }
  let mo = null;
  function observe() {
    if (mo || typeof MutationObserver === 'undefined' || !document.body) return;
    mo = new MutationObserver((list) => {
      if (lang !== 'en') return;
      for (const m of list) {
        if (m.type === 'characterData') doText(m.target);
        else if (m.type === 'attributes') doAttr(m.target, m.attributeName);
        else for (const n of m.addedNodes) walk(n);
      }
    });
    mo.observe(document.body, { subtree: true, childList: true, characterData: true, attributes: true, attributeFilter: ATTRS });
    if (document.title) document.title = tr(document.title);
  }
  // вернуть всё на русский
  function restore(node) {
    const tw = document.createTreeWalker(node, NodeFilter.SHOW_ELEMENT | NodeFilter.SHOW_TEXT);
    let n = tw.currentNode;
    while (n) {
      if (n.nodeType === 3) { if (n.__ru !== undefined && n.data === n.__en) n.data = n.__ru; n.__ru = n.__en = undefined; }
      else if (n.__trA) { for (const a in n.__trA) { const r = n.__trA[a]; if (n.getAttribute(a) === r.en) n.setAttribute(a, r.ru); } n.__trA = {}; }
      n = tw.nextNode();
    }
  }
  const subs = [];
  function setLang(l) {
    l = l === 'en' ? 'en' : 'ru';
    if (l === lang) return;
    lang = l;
    try { localStorage.setItem(KEY, JSON.stringify(l)); } catch { /* */ }
    document.documentElement.lang = l;
    if (l === 'en') walk(document.body); else restore(document.body);
    for (const f of subs) { try { f(l); } catch { /* */ } }
  }
  function start() {
    document.documentElement.lang = lang;
    if (lang === 'en') walk(document.body);
    observe();
  }
  if (typeof document !== 'undefined') {
    if (document.body) start(); else document.addEventListener('DOMContentLoaded', start);
  }
  root.I18N = { tr, setLang, get lang() { return lang; }, onChange: (f) => subs.push(f), EN, PAT };
  root.T = tr;
})(typeof window !== 'undefined' ? window : globalThis);
