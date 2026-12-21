# Drisp · Streaming audio experiments

**English overview** · This repository contains a Linux x86-64 utility for generating reference audio for noise suppression experiments. It takes an audio recording and produces a mono 48 kHz PCM WAV file for comparison with the original.

The public code covers reference processing. The trained model and the FastSpeak integration are separate from this repository.

- [C bridge](engine/bridge.c)
- [JavaScript runner](engine/index.js)

Usage and environment requirements follow in Russian.

---

<img src="assets/icon.svg" width="64" height="64" alt="">

# drisp

Экспериментальный проект по обучению собственного потокового шумоподавления
с нуля. Планируем использовать Krisp из Discord как учителя для разметки
аудиопар, затем подключить обученную модель к пользовательскому аудиопротоколу.

Сейчас в проекте есть локальный инструмент для получения эталонных результатов
Krisp на Linux x86-64. Обучение и адаптер протокола в планах.

### Прогон аудио через Krisp

```bash
./drisp recording.mp3
./drisp recording.wav cleaned.wav
```

На выходе WAV с одним каналом, 48 кГц, PCM 16 бит. По умолчанию файл
`*.krisp.wav` появляется рядом с исходником. Можно подать любой аудиоформат,
который читает FFmpeg. Если файл назначения уже существует, команда завершится
с ошибкой.

### Подготовка на другой машине

Нужны Discord Stable **1.0.172** для Linux x86-64, FFmpeg, Clang и заголовки
Node-API (на Debian/Ubuntu пакет `libnode-dev`). Для скачивания модуля
также нужны Node.js и curl.

```bash
./fetch-krisp
```

Команда скачивает модуль и модели с CDN Discord и проверяет SHA-256 пакета.
По умолчанию `drisp` ищет бинарник в `~/.config/discord/app-1.0.172`.
Указать другой путь можно через `DISCORD_HOST_DIR`.

Krisp проверяет контрольную сумму исполняемого файла, поэтому для этой
версии модуля требуется соответствующий оригинальный бинарник Discord.
Утилита запускает его в отдельном временном каталоге в режиме без окна.
Она не использует учётную запись Discord и обрабатывает файлы локально.
