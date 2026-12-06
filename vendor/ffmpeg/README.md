Сюда сборка (GitHub Actions) сама кладёт ffmpeg и ffprobe:
- `win/ffmpeg.exe`, `win/ffprobe.exe` — сборка gyan.dev «full» (в ней есть HAP/snappy и DXV)
- `mac/ffmpeg`, `mac/ffprobe` — сборка ffmpeg.martin-riedl.de (Intel или Apple Silicon)

Для запуска из исходников (`npm start`) положите их сюда вручную или установите ffmpeg в систему.
