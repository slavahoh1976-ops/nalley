# Медиасервер

Живёт в репозитории VLP отдельной папкой; к VLP отношения не имеет.

Медиасервер VIDEO LAND: запуск видео по колонкам, как в Resolume. Слои, группы, эффекты, таймкод, вывод на любой дисплей.

- **Скачать:** https://slavahoh1976-ops.github.io/nalley/mediaserver/download/
- **Онлайн:** https://slavahoh1976-ops.github.io/nalley/mediaserver/

Windows 10/11 — установщик (без прав администратора) и версия без установки.

## Устройство
- `index.html` — вся программа одним файлом.
- `desktop/electron` — оболочка для Windows: окна выхода на дисплеи, автообновление.
- `VERSION` — версия; должна совпадать с `MS_VERSION` в `index.html`. Пуш в `main` с изменениями в `mediaserver/` → GitHub Actions (`.github/workflows/mediaserver.yml`) собирает выпуск `mediaserver-v<версия>`. Он никогда не помечается «последним», чтобы не мешать обновлениям VLP.
- `download/` — страница загрузки.
