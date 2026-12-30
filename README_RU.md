<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <a href="README_ZH.md">🇨🇳 中文</a> • <b>🇷🇺 Русский</b>
</p>

<p>
  <b>Открытый нативный порт Grand Theft Auto: San Andreas (PC v1.0) для Nintendo Switch (HorizonOS / ARM64)</b><br>
  Написан на C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code> и <code>OpenAL Soft</code> — на основе декомпиляции <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">
    <img src="https://img.shields.io/badge/Релиз-v0.9.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.9.1 BETA">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/OTA%20Обновление-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
  </a>
  <a href="readme-dump_RU.md">
    <img src="https://img.shields.io/badge/%D0%93%D0%B0%D0%B9%D0%B4-%D0%94%D0%B0%D0%BC%D0%BF%20GTA%20SA%20PC%20v1.0-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white" alt="Как сдампить GTA SA PC v1.0">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/Лицензия-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Платформа-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Принцип-100%25%20Бесплатно%20%7C%20BYOA-blue?style=for-the-badge" alt="Бесплатно и BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Сообщество-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Поддержать-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Поддержать на Tako">
  </a>
</p>

<p>
  <a href="readme-dump_RU.md">Гайд по дампу</a> •
  <a href="#-скачивание-и-установка">Установка</a> •
  <a href="#-текущий-статус-v091-beta">Статус</a> •
  <a href="#%EF%B8%8F-архитектура-и-сборка-из-исходников">Сборка</a> •
  <a href="#-faq-по-поддержке-модов">Моды FAQ</a> •
  <a href="#%EF%B8%8F-антивирусы-и-контрольные-суммы-sha-256">SHA-256</a> •
  <a href="#%EF%B8%8F-дорожная-карта">Roadmap</a> •
  <a href="#-сообщество-поддержка-и-благодарности">Авторы</a> •
  <a href="#-лицензия">Лицензия</a>
</p>

</div>

---

> [!WARNING]
> **Отказ от ответственности, политика BYOA и борьба с пиратством**
> - **100% БЕСПЛАТНО, некоммерческий проект с открытым исходным кодом (`GPL-3.0-or-later`):** Никогда не платите за CarlNX и не распространяйте его через платные ссылки.
> - **Строго BYOA (Bring Your Own Assets):** В этом репозитории и релизе `v0.9.1 BETA` **нет** защищённых авторским правом файлов Rockstar Games / Take-Two Interactive, исполняемых файлов игры, пакетов `.nsp` или `prod.keys`. Вы должны использовать собственные легальные файлы **GTA: San Andreas PC v1.0**.
> - **Поддержка:** Помощь оказывается только для проверенных чистых установок PC v1.0. Пиратские или сильно модифицированные сборки — на ваш страх и риск (**DWYOR**).
> - *«NX»* относится исключительно к **Nintendo Switch** (кодовое имя консоли Nintendo) и не связано с какими-либо сторонними группами.

> [!IMPORTANT]
> **Требуется Title Takeover:** Всегда удерживайте **`R`** при запуске установленной игры на Switch, чтобы открыть Homebrew Menu с **полным доступом к ОЗУ (Full RAM)**. **Режим апплета (Альбом) НЕ поддерживается.**

---

## ✨ Главное в релизе (`v0.9.1 BETA`)

### Что нового в `v0.9.1 BETA`
- **Более плавная игра:** 85 основных шейдеров теперь создаются во время экрана загрузки, а не посреди игры; остальные запоминаются для следующего запуска (`user/carlnx_shaders.txt`). Мелкие текстуры подготавливаются заранее, а ограничение 30 FPS больше не превышается после подтормаживания.
- **Экспериментальные апскейлеры (по умолчанию выключены):** В `Debug Menu → SETTINGS → Upscaler / Sharpening` доступны **SGSR v1** и **FSR 1.0** (3D-сцена в 67% с последующим увеличением) и **AMD CAS** (только резкость). HUD, меню и текст всегда остаются в полном разрешении. В одном прогоне бенчмарка на Switch V2 (портативный режим, игра в 1080p, разгон) SGSR v1 поднял Gant Bridge с `42,7` до `60,0 FPS`; там, где ограничивает CPU, прирост меньше.
- **Проверка при запуске в стиле аркадных автоматов:** Показывает консоль, прошивку, файлы игры и вывод звука при каждом запуске. Продолжается через 10 секунд или по нажатию `A` / `+`. `L3 + R3` открывает тест звука. Если файлов игры не хватает, экран предупреждения выводит их список и подаёт сигнал.
- **Подробные отчёты бенчмарка:** Время кадра для игры, потока рендеринга и GPU, что ограничивает частоту кадров, причина каждого долгого подтормаживания и используемый апскейлер.

### Из `v0.9.0 RC`
- **Интерфейс настройки контроллера и автоопределение (Controller Setup UI):** Наглядные схемы **Joy-Con (портативный / раздельный)** и **Pro Controller** с динамическими подписями кнопок для раскладок **`MODERN`** и **`PS2 CLASSIC`**. Режим **`AUTO`** автоматически меняет схему и подменю (`JOY-CON SETTINGS` / `PRO CON SETTINGS`) при переключении контроллера, а инверсия левого стика объединена в `INVERT LEFT STICK` (`OFF / X / Y / BOTH`).
- **Переработка нативного HD Rumble (`libnx`):** Двухдиапазонная вибрация (низкие + высокие частоты) с плавными огибающими, мягкими лимитами амплитуды для каждого типа контроллера и уникальными профилями (лёгкое/тяжёлое оружие, ближний бой, столкновения, взрывы, поезда, лёгкая вибрация двигателя). Добавлены **стерео-панорамирование L/R**, настройка **`VIBRATION STRENGTH`** (`LOW 50%` / `NORMAL 75%` / `STRONG 100%`) с мгновенным тест-импульсом и защита от залипания вибрации при паузе, сне/HOME или смене контроллера.
- **Фото- и видеорежим свободной камеры (Freecam Photo & Video Mode):** Режим **штатива / управления CJ (`MINUS`)** с опцией **отслеживания CJ (`R3`)**, **24 ванильные позы CJ (100% BYOA)** с прокруткой/фиксацией кадра (`L + крестовина ↑/↓`) и поворотом CJ даже при заморозке времени (`L + крестовина ←/→`), зум/FOV (`крестовина ↑/↓`), наклон камеры Roll (`R + крестовина ←/→`), **Time Scale** (`1.0x / 0.5x / 0.25x / Freeze`), **Clean HUD (`Y`)** и защита сохранений (автовыход перед сохранением, чтобы замедление не попало в `GTASAsf*.b`).
- **Режим бенчмарка (5 сцен):** Доступен в `Debug Menu → SETTINGS → Run Benchmark (5 Passes)`. 5 детерминированных прогонов (Grove Street, Vinewood, Downtown LS, Gant Bridge в дождь/туман, Las Venturas Strip ночью) с прогревом стриминга, **оверлеем в стиле GTA V** (подсказка выхода `B`, сегментированная шкала FPS, `AVG / 1% Low / ms`, динамическая шкала RAM), **телеметрией железа только для чтения** (модель Switch `V1 Erista / V2 Mariko / Lite / OLED` или эмулятор, версия HOS, живые частоты CPU/GPU/RAM через `GetClockRate` без вмешательства в `sys-clk`), итоговой таблицей, автосохранением в `sdmc:/switch/CarlNX/carlnx_benchmark.txt` и защитой от провала под карту (Anti-«Blue Hell»).

### Из `v0.8.1 BETA` и `v0.8.0 BETA`
- **Корректный 16:9 Widescreen:** HUD, радар, тексты меню и карта паузы сохраняют правильные пропорции 4:3 без растягивания (`WIDESCREEN` включён по умолчанию).
- **Расширенное Debug-меню (`L3 + R3`):** 101 сюжетная миссия, 31 скин сюжетных персонажей, интерьеры, 35 точек телепорта, синхронизация часов консоли и `Cancel Mission`.
- **Переназначение кнопок и гироскоп:** Раздельная настройка управления пешком и в транспорте для `MODERN` и `PS2 CLASSIC` (`settings.ini`), плюс опциональное прицеливание гироскопом (по умолчанию выкл.).
- **Улучшенный стриминг и быстрый выход:** Бюджет стриминга до 128 МБ, переиспользование текстур и буферов Mesa, выход в HOME меньше чем за секунду, экран диагностики недостающих файлов и ротация 5 логов.
- **Опциональная поддержка модов (`CarlNX-Mods` — ЭКСПЕРИМЕНТАЛЬНО):** ARM64 ASI Loader, песочница CLEO5 и ModLoader в ПК-установщике `v0.8.1` (выкл. по умолчанию).

### Сопутствующие инструменты и проверенная основа
- **OTA-обновления без ПК ([`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)):** Открытый Switch-лаунчер с проверкой SHA-256 для обновления `gta_sa.nro` по Wi-Fi с атомарной заменой и откатом — строго BYOA.
- **Интро-ролики и звук:** Нативное воспроизведение MPEG-1/MP2 через MIT [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) (`0` пропущенных кадров на стоковых частотах Switch V2), вывод OpenAL Soft `48000 Hz`, переключение радио без подвисаний, стабильные `30.0 FPS` в мини-игре лоурайдеров, режим Walkman (радио пешком) и User Tracks (`dr_mp3`).
- **Сенсорный экран и клавиатура читов:** Нативный тачскрин в портативном режиме для меню/карты/Debug-меню и ввод официальных ПК-читов через клавиатуру Switch (`swkbd`).
- **Диагностика и форвардер:** Неблокирующий логгер 64 КБ на 2-м ядре, дампы сбоев (`addr2line`), опциональная телеметрия SaltyNX, иконки **Kenney CC0** и гайд по NRO-to-NSP форвардеру ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Текущий статус (`v0.9.1 BETA`)

| Компонент | Статус | Подробности |
| :--- | :---: | :--- |
| **Загрузка и экран** | ✅ | Чистый запуск через Title Takeover; **720p портатив / 1080p док**; пропорциональный 16:9 HUD/радар/карта |
| **Интро-видео (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Нативное воспроизведение через MIT `pl_mpeg` (0 дропов на стоке Switch V2; безопасный пропуск при отсутствии) |
| **Геймплей и мини-игры** | ✅ | Стабильный `cdstream`; **58–60 FPS** (лёгкий разгон) / **46–52 FPS** (сток); лоурайдеры **30.0 FPS**; Галерея **142–153 мс** |
| **Звук (SFX, диалоги и радио)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis**, вывод **`48000 Hz`**; мгновенное переключение радио и исправление тишины в интерьерах |
| **Walkman и User Tracks** | ✅ | Радио пешком (вкладка `AUDIO`) + `.mp3` (`dr_mp3`), `.ogg`, `.wav` в `user/User Tracks/` |
| **Управление, UI, гироскоп и HD Rumble** | ✅ | Визуальный **Controller Setup UI** с **AUTO**-определением, **`MODERN` / `PS2 CLASSIC`**, ремап, **гироскоп** и **двухдиапазонный Stereo L/R HD Rumble** |
| **Freecam Photo & Video Mode** | ✅ | Штатив / управление CJ (`MINUS`), слежение (`R3`), **24 ванильные позы**, стоп-кадр, зум/наклон, Time Scale и Clean HUD (`Y`) |
| **Бенчмарк и телеметрия** | ✅ | 5-проходный бенчмарк в стиле GTA V (`Debug Menu → SETTINGS`), шкалы FPS/RAM, read-only модель/HOS/частоты, отчёт `carlnx_benchmark.txt` |
| **Экран проверки при запуске** | ✅ | Проверка в стиле аркадных автоматов при каждом запуске (10 с, `A` / `+` — пропустить), тест звука (`L3 + R3`) и экран предупреждения с сигналом, если не хватает файлов игры |
| **Апскейлер / резкость** | 🧪 | **ЭКСПЕРИМЕНТАЛЬНО**, по умолчанию выключено (`Debug Menu → SETTINGS`): **SGSR v1**, **FSR 1.0**, **AMD CAS**; HUD в полном разрешении. Проверено на Switch V2 в портативном режиме, в доке ещё нет |
| **Сенсорный экран (портатив)** | ✅ | Нативный тач `libnx` в меню, карте (перетаскивание/зум/метки) и Debug-меню; отключён в геймплее и доке |
| **Debug-меню, читы, скины и спавнер** | ✅ | **`L3 + R3`** — двухколоночное меню, ввод читов (`swkbd`), 17 читов на транспорт + джетпак, спавнер (`46` ID), смена скинов (31 сюжетный + `RESTORE CJ`), 101 миссия, интерьеры и 35 телепортов |
| **Сохранения** | ✅ | Атомарная запись в `sdmc:/` — все **8 слотов PC v1.0** (`GTASAsf1..8.b`) и `settings.ini` (100% совместимость с ПК) |
| **SaltyNX / Status Monitor** | ✅ | Вывод FPS и разрешения из `gta_sa.nro` (нужен SaltyNX ≥ 0.7.0 и `SaltyNXOverlay=1` в `settings.ini`; выкл. по умолчанию) |
| **Логгер и отчёты о сбоях** | ✅ | Неблокирующий логгер 64 КБ (`user/carlnx.log`, 5 файлов), отпечаток железа/эмулятора и смещения `addr2line` |
| **ПК-установщик (`v0.8.1`)** | ✅ | Остаётся на версии **`v0.8.1`** (EN/ID Windows `--onedir`, проверка PC v1.0, **Jetpack Downgrader**). После установки замените `gta_sa.nro` на **`v0.9.1 BETA`** |
| **OTA-обновление (`GantonLauncher`)** | ✅ | Приложение-компаньон ([`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)) для обновления `.nro` по Wi-Fi с проверкой SHA-256 |
| **Ручные моды и GXT** | ✅ | Поддерживается прямая замена файлов (`gta3.img`, текстуры, данные, русификаторы `.gxt`) |
| **CLEO и ModLoader (`CarlNX-Mods`)** | 🧪 | **ЭКСПЕРИМЕНТАЛЬНО**, выкл. по умолчанию. Отдельный пакет [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) (ARM64 ASI Loader, песочница `CLEO5` и `ModLoader` совместно с **FuraHan**) |

---

## 🚀 Скачивание и установка

> [!TIP]
> **Не знаете, как подготовить файлы PC v1.0 с диска DVD, из Steam или Rockstar Games Launcher?** Откройте пошаговую инструкцию для новичков:
>
> [![Как сдампить GTA SA PC v1.0](https://img.shields.io/badge/%D0%93%D0%B0%D0%B9%D0%B4%20%D0%B4%D0%BB%D1%8F%20%D0%BD%D0%BE%D0%B2%D0%B8%D1%87%D0%BA%D0%BE%D0%B2-%D0%94%D0%B0%D0%BC%D0%BF%20PC%20v1.0%20(DVD%20%7C%20Steam%20%7C%20RGL)-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white)](readme-dump_RU.md)
>
> Другие языки: [🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

### Требования
- Nintendo Switch с **Atmosphere CFW**
- Оригинальные файлы **GTA: San Andreas PC v1.0** (включая все 16 файлов `audio/streams`; одна только папка `audio` — `>= 2.4 ГБ`)
  - *Лицензионная копия 1.01, 2.0 DVD, Steam или Rockstar Games Launcher?* Используйте открытый патчер [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases).
- **Рекомендуемая карта памяти:** **microSD класса A2** в формате **FAT32** для стабильной подгрузки мира и работы HorizonOS.
- *(Опционально)* **SaltyNX ≥ 0.7.0** + Status Monitor / Ultrahand (`SaltyNXOverlay=1` в `settings.ini`).
- Официальные релизы содержат только **`.nro`**. Инструкция по созданию иконки в меню HOME — в [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Вариант 1: Обновление существующей установки (`v0.9.1 BETA` — только `.nro`)
1. Скачайте **`gta_sa.nro`** из [**релиза `v0.9.1 BETA` на GitHub**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1).
2. Замените файл `sdmc:/switch/CarlNX/gta_sa.nro` на вашей microSD (данные игры, `settings.ini` и сохранения не затрагиваются).
3. Запустите **CarlNX** через **Title Takeover** (удерживая `R` при запуске установленной игры).

### Вариант 2: Первая установка через ПК-установщик (Windows)
> ПК-установщик остаётся на версии **`v0.8.1`** — установите ресурсы игры, затем обновите `gta_sa.nro` до `v0.9.1 BETA`.
1. Скачайте **`CarlNX_v0.8.1_BETA.zip`** из [релиза `v0.8.1`](https://github.com/Holymagi/CarlNX/releases) и распакуйте **`CarlNX_Installer_v0.8.1_win64.zip`** (папка `_internal/` должна оставаться рядом с `CarlNX_Installer.exe`).
2. Запустите **`CarlNX_Installer.exe`**, выберите чистую папку **GTA: San Andreas PC v1.0** и целевую папку `sdmc:/switch/CarlNX/` (по желанию добавьте MP3 для User Tracks).
3. Скачайте **`gta_sa.nro`** из [**`v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) и замените `sdmc:/switch/CarlNX/gta_sa.nro`.
4. Запустите **CarlNX** через **Title Takeover**!

### Вариант 3: Обновление прямо на Switch без ПК (`GantonLauncher`)
Когда ресурсы PC v1.0 уже на карте, обновляйте `gta_sa.nro` по Wi-Fi:
1. Скачайте **`GantonLauncher.nro`** из [**Holymagi/GantonLauncher Releases**](https://github.com/Holymagi/GantonLauncher/releases) и поместите в `sdmc:/switch/GantonLauncher/GantonLauncher.nro`.
2. Запустите через **Title Takeover (Full RAM)**, подключитесь к Wi-Fi и нажмите **`X` (CHECK UPDATE)**.

<details>
<summary><b>Вариант 4: Ручная структура папок (нажмите, чтобы раскрыть)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Бинарник CarlNX v0.9.1 BETA
├── anim/                    # [Обязательно] Из PC v1.0
├── audio/                   # [Обязательно] CONFIG, SFX, streams из PC v1.0
├── data/                    # [Обязательно] Из PC v1.0
├── models/                  # [Обязательно] Из PC v1.0
├── movies/                  # [Опционально] Logo.mpg и GTAtitles.mpg из PC v1.0
├── text/                    # [Обязательно] Из PC v1.0 (сюда же кладутся GXT-переводы)
├── carlnx_install.log       # Лог установщика
├── carlnx_benchmark.txt     # Автоматический отчёт 5-проходного бенчмарка
└── user/
    ├── Gallery/             # Фотографии с внутриигровой камеры
    ├── User Tracks/         # Своя музыка .mp3 / .ogg / .wav
    ├── alsoft.ini           # Автоконфиг OpenAL Soft
    ├── settings.ini         # Настройки (управление, мёртвая зона, HD Rumble, SaltyNX, Walkman)
    ├── carlnx.log           # Диагностический лог (ротация: carlnx.prev.log .. prev4.log)
    ├── carlnx_shaders.txt   # Список шейдеров для подготовки при следующем запуске (создаётся сам)
    └── GTASAsf1..8.b        # Слоты сохранений (совместимы с PC v1.0)
```

</details>

### Быстрое управление
- **`L3 + R3`**: Открыть / закрыть **Debug-меню, читы, скины, Walkman (`AUDIO`), Freecam и Benchmark**
  - **`SETTINGS → Run Benchmark (5 Passes)`**: Запуск 5-проходного бенчмарка (`B` — безопасная отмена)
  - **`SETTINGS → Upscaler / Sharpening`**: `OFF` / `AMD CAS` / `SGSR v1` / `FSR 1.0` (экспериментально)
  - **`PLAYER → Enter PC Cheat Code (Keyboard)`**: Ввод ПК-читов через клавиатуру Switch (`swkbd`)
- **Freecam Photo & Video Mode** *(Debug Menu → `FREECAM`)*:
  - **`MINUS`**: Переключение **Камера ↔ Управление CJ (Штатив)** (`R3` включает **Слежение за CJ**)
  - **`X`**: **Time Scale** (`1.0x → 0.5x → 0.25x → Freeze`) | **`Y`**: **Clean HUD**
  - **`Крестовина ←/→`**: 24 позы CJ | **`Крестовина ↑/↓`**: Зум (FOV) | **`L + ←/→`**: Поворот CJ | **`L + ↑/↓`**: Кадр позы | **`R + ←/→`**: Наклон камеры | **`R + ↑/↓`**: Пауза/цикл позы и сброс
- **Options → Controller Setup**: Схемы **Joy-Con / ProCon** (`AUTO`), **`MODERN` / `PS2 CLASSIC`**, **`VIBRATION STRENGTH`**, **`STICK DEADZONE`**, **`INVERT LEFT STICK`**, **`Redefine Controls`** и **`GYRO AIMING`**.
- **`ZL` / `ZR`**: Прицеливание/захват и стрельба *(пешком, вкл. снайперку)*; аналоговый тормоз/задний ход и газ *(в транспорте)*.

---

## 🏗️ Архитектура и сборка из исходников

CarlNX сохраняет совместимость с настольной версией, изолируя код Nintendo Switch (`#ifdef __SWITCH__`) на уровне платформы:
- **Ядро игры (`src/Game/`)**: Компилируется строго под `-std=gnu++98` (`CarlNXDebugMenu`, `CarlNXWalkman`, `CarlNXTouch`, `CarlNXPose`, `CarlNXBenchmark`).
- **Слой изоляции C11 (`port/linux/platform/switch_boot.c`, `switch_pcb.c`, `switch_saltynx.c`, `switch_diag.c`)**: Изолирует заголовки `libnx`, чтение модели/HOS/частот `clkrst` (read-only), дампы исключений, клавиатуру `swkbd`, обёртку `48000 Hz`, двухдиапазонный HD Rumble, сенсорный ввод и SaltyNX через `extern "C"`.
- **Графика, стриминг, видео и звук (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2, асинхронный `cdstream` (`pread` + mutex), OpenAL Soft 1.21.1 + Vorbis + `dr_mp3` и MIT `pl_mpeg`.

### Кросс-компиляция `.nro` с помощью devkitPro (`devkitA64`)
Установите **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`) и выполните в оболочке devkitPro MSYS2 / Linux:

```bash
export PKG_CONFIG_LIBDIR=/opt/devkitpro/portlibs/switch/lib/pkgconfig

cmake -G "Unix Makefiles" -S port/linux -B build/switch \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_ARCH=aarch64 \
  -DGTASA_PORT_VULKAN=off \
  -DGTASA_PORT_MOVIES=plmpeg \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON \
  -DGTASA_NRO_VERSION=1.0.0-rc1

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Готовый файл: `build/switch/gta_sa.nro`. Правила оформления кода и PR — в [`CONTRIBUTING.md`](CONTRIBUTING.md).

---

## 🧩 FAQ по поддержке модов
- **Работают ли ручные моды с заменой файлов?**
  **Да.** Замена скинов/машин в `models/gta3.img`, текстуры, правки данных и русификаторы `.gxt` работают при установке в файлы PC v1.0 перед копированием на Switch. *(Тяжёлые сборки — DWYOR, обычно 38–45 FPS.)*
- **Поддерживаются ли CLEO и ModLoader (`.asi`)?**
  **В активной разработке / ЭКСПЕРИМЕНТАЛЬНО.** Обычные Windows x86 `.asi` на Switch не запускаются; отдельный репозиторий [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) разрабатывает нативные ARM64-порты **Ultimate ASI Loader** (`CarlNX-ASI.nro`), песочницы **CLEO5** и **ModLoader** совместно с **FuraHan**. Всегда делайте резервную копию сохранений и используйте совпадающую версию символов.

---

## 🛡️ Антивирусы и контрольные суммы SHA-256

### Бинарник `v0.9.1 BETA` (текущий релиз)
| Файл (`v0.9.1 BETA`) | Размер | SHA-256 |
| :--- | :---: | :--- |
| `gta_sa.nro` | `12.99 МиБ` (`13 622 385` байт) | `a7c5e079ae1bdf52c1457d0310355b8328feffe2cad1089a8ac042132bd6cd4d` |
| `gta_sa.elf.symbols.txt` *(для отчётов о сбоях и модов, для игры не нужен)* | `2.80 МиБ` (`2 941 059` байт) | `683779fb757cae584b02fcb9c17a6c95d9517c12c5ffb50eee29f1852a3d197f` |

<details>
<summary><b>Контрольные суммы ПК-установщика v0.8.1 BETA и заметка об антивирусах (нажмите, чтобы раскрыть)</b></summary>

> [!NOTE]
> **Ложные срабатывания `CarlNX_Installer`:** Установщик Windows собран через **PyInstaller `--onedir --noupx`** без платного сертификата подписи кода, поэтому отдельные эвристические движки на VirusTotal могут выдавать предупреждение (в Windows Defender, BitDefender, CrowdStrike, Avast, AVG и ClamAV файл чист). Исходный код всегда открыт: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py).

| Файл (`v0.8.1 BETA`) | Размер | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *(архив)* | `21.98 МиБ` | `876af8862d256cc8588f73f7ea271c4ca3419f00aadd3c77a210ab758308ada3` |
| `CarlNX_Installer_v0.8.1_win64.zip` | `15.53 МиБ` | `c8bc40bd0c40f0950d0fe6ea80789f7efa04cbb3671e7fe7f0439238fc233948` |
| `CarlNX_Installer.exe` | `3.36 МиБ` | `1bbccceb4ae53cf48f8e878eb18ec9b0db78a8ddc9bc82d1db9d66b2fbacf5f1` |
| `gta_sa.nro` *(v0.8.1)* | `12.77 МиБ` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *(v0.8.1, для модов)* | `2.78 МиБ` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

</details>

---

## 🐞 Известные проблемы
- Редкие короткие подтормаживания при быстрой телепортации или скоростной езде по Сан-Фиерро из-за загрузки текстур Mesa/nouveau (снижены пулом буферов, переиспользованием текстур и бюджетом 128 МБ).
- В режиме штатива Freecam снайперская винтовка, РПГ и фотоаппарат не работают, так как требуют вида от первого лица; детализация удалённых объектов снижается, если CJ уходит далеко от камеры.
- Взрыв авиалайнера через Debug-меню во время кат-сцены полёта может временно заблокировать HUD и кнопку Start до сброса другой активностью.
- Экспериментальные апскейлеры ещё не проверены в доке, включая подключение и отключение дока при включённом апскейлере. При проблемах укажите `DbgUpscaler=0` в `settings.ini`.
- `CarlNX-Mods` находится в экспериментальной стадии и требует совпадающих символов релиза.

---

## 🛠️ Дорожная карта

### Актуальные и ближайшие этапы
- **`v0.9.1 BETA` (более плавная игра, проверка при запуске и экспериментальные апскейлеры) — последнее обновление с новыми функциями перед `v1.0.0`**
  - [x] **Подготовка шейдеров и текстур**: 85 встроенных шейдеров, личный список шейдеров игрока и запас мелких текстур против подтормаживаний
  - [x] **Проверка при запуске в стиле аркадных автоматов**: Проверка консоли и файлов игры, тест звука и экран предупреждения с сигналом
  - [x] **Экспериментальные апскейлеры (по умолчанию выключены)**: AMD CAS, SGSR v1 и FSR 1.0 в Debug-меню *(генерация кадров FG пропущена из-за ограничений Tegra X1)*
  - [x] **Feature Freeze**: До `v1.0.0` — только исправления ошибок
- **`v1.0.0 RC1 – RC3` (Кандидаты в релиз)**
  - [ ] **Две небольшие настройки (тестируются)**: `VSYNC` в `Options → Display → Advanced` и `Upscaler Mode` (QUALITY 67% / BALANCED 59% / PERF 50% / ULTRA 33%) для SGSR v1 и FSR 1.0 в Debug-меню
  - [ ] **Стресс-тестирование на реальных консолях**: Switch V1/V2/Lite/OLED, 100% совместимость сохранений PC v1.0, сюжетные миссии, мини-игры и сон/пробуждение
  - [ ] **Только критические исправления**: Стабилизация без архитектурных изменений
- **`v1.0.0 Stable` (Первый стабильный релиз)**
  - [ ] **Стабильный нативный порт для Switch**: Финальный `gta_sa.nro`, установщик BYOA и релизный трейлер
  - [ ] **Официальная экосистема `CarlNX-Mods`**: Нативные ARM64 **CLEO5** (песочница), **ModLoader** и **Ultimate ASI Loader** совместно с **FuraHan**
- **После `v1.0.0` (`v1.0.1` / `v1.2.0` и долгосрочные планы)**
  - [ ] **`v1.0.1`**: Поддержка CJK / UTF-8/GBK в `CText` и динамический TTF-атлас шрифтов (`stb_truetype` / FreeType)
  - [ ] **`v1.2.0`**: Полноценный **PS2 Menu Style** и меню настроек экрана с безопасными фоллбэками GXT
  - [ ] **Исследования**: Оценка перехода на **`deko3d`**, кодек **Opus** для User Tracks и развитие инструментов `CarlNX-Mods`

<details>
<summary><b>Завершённые релизы (v0.2.0 – v0.9.0 RC)</b></summary>

- [x] **`v0.9.0 RC`**: Controller Setup UI с автоопределением, двухдиапазонный и стерео HD Rumble (`VIBRATION STRENGTH`), Freecam Photo & Video Mode (24 ванильные позы CJ) и бенчмарк из 5 проходов с телеметрией только для чтения
- [x] **`v0.8.1 BETA`**: Пропорциональный 16:9 Widescreen Fix, расширенное Debug-меню (101 миссия, 31 скин, интерьеры, 35 телепортов, Freecam), стриминг 128 МБ, быстрый выход, ротация 5 логов и опциональный `CarlNX-Mods` в установщике
- [x] **`v0.8.0 BETA`**: Переназначение кнопок, опциональный 6-осевой гироскоп, пул буферов загрузки текстур 64 КБ и исправления отключения контроллеров
- [x] **`v0.7.0 BETA`**: Неблокирующее логирование на 2-м ядре + дампы сбоев, интро-ролики `pl_mpeg` (0 дропов), 30 FPS в лоурайдерах, `48000 Hz` OpenAL, клавиатура читов `swkbd` и вкладка `SPAWNER`
- [x] **`v0.6.0 BETA`**: Двухколоночное Debug-меню, смена скинов, Walkman Mode, тачскрин в портативе, фикс `ES2Shader::Select()` и гайд по NRO-to-NSP
- [x] **`v0.5.0 BETA`**: Фикс тишины в интерьерах, `alsoft.ini`, `MODERN`/`PS2 CLASSIC`, телеметрия SaltyNX и `--onedir` установщик
- [x] **`v0.2.0 – v0.4.1 BETA`**: Запуск на реальной Switch, 8 атомарных слотов сохранений, OpenAL Soft + Vorbis, `dr_mp3`, иконки Kenney, HD Rumble, стабильный `cdstream` и ПК-установщик

</details>

---

## 🐛 Сообщения об ошибках
При создании issue о вылете, зависании или проблемах со звуком/FPS приложите:
1. Модель Switch, версию прошивки / Atmosphere, данные microSD и профиль частот (сток или разгон).
2. Чёткие шаги воспроизведения.
3. Файл `carlnx.log` (а также `carlnx.prev.log` и краш-репорт Atmosphère при вылете) из `sdmc:/switch/CarlNX/user/`, плюс `carlnx_benchmark.txt` при проблемах производительности.

---

## 🤝 Сообщество, поддержка и благодарности

Мы рады **тестировщикам на реальных консолях** и **разработчикам C++ / Switch Homebrew**! Перед открытием Pull Request ознакомьтесь с [`CONTRIBUTING.md`](CONTRIBUTING.md).

- **OTA-лаунчер (`GantonLauncher`)**: [https://github.com/Holymagi/GantonLauncher](https://github.com/Holymagi/GantonLauncher)
- **Discord** *(Ganton Project / NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Группа WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Канал WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Добровольная поддержка (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — поддержка **Индонезии и международных платежей** (карты, QRIS, кошельки) *(полностью добровольно — CarlNX всегда останется бесплатным и открытым)*

### Благодарности
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Исходная декомпиляция GTA: San Andreas PC v1.0 на C++
- **devkitPro / libnx** — Инструментарий для homebrew Nintendo Switch
- **OpenAL Soft** — Аудиодвижок
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Однофайловый MIT-декодер MPEG-1/MP2 для интро-роликов
- **[MasaGratoR](https://github.com/masagrator)** — Протокол SaltyNX и Status Monitor Overlay
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS и FSR 1.0** (`MIT`) и **[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr) (Qualcomm)** (`BSD-3-Clause`) — Шейдеры экспериментальных апскейлеров ([`docs/third-party.md`](docs/third-party.md))
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Иконки кнопок Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Однофайловый MP3-декодер для User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Открытый патч-даунгрейдер до PC v1.0 (внешняя ссылка, не встроен)
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Ведущий разработчик, порт на Nintendo Switch и сопровождение
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Соразработчик и тестирование (GInput, логирование и ARM64-порт **`CarlNX-Mods`**)
- **Бета-тестеры и сообщество** — **Poro**, **Makiii**, **wwwwwe4331**, **Young Fellas**, **Rain (`rainftp`)**, **multifucctional**, **TwinFauza**, **StevensND**, **Maulana Alif Ramadhan** и всё сообщество Ganton Project / NS3DX+ / CarlNX
- **Claude** — AI-контрибьютор (портирование, архитектура, отладка и помощь с кодом)
- **Gemini** — AI-контрибьютор (отладка, анализ логов телеметрии, планирование релизов и документация)

---

## 📄 Лицензия

- **CarlNX (Project Ganton)** — платформенный слой Nintendo Switch (`port/linux/`), скрипты сборки, установщик BYOA (`tools/installer/`) и документация:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Базовый движок (`sa_modern`)**: Основан на **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** и вкладе его участников.

Весь оригинальный исходный код и инструменты в этом репозитории распространяются под лицензией **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — полный текст см. в [LICENSE](LICENSE). Лицензия не распространяется на защищённые авторским правом ресурсы **Grand Theft Auto: San Andreas** (Rockstar Games / Take-Two Interactive — **строго BYOA**), а сторонние библиотеки и иконки сохраняют свои исходные лицензии.

