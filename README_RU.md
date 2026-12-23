<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <a href="README_ZH.md">🇨🇳 中文</a> • <b>🇷🇺 Русский</b>
</p>

<p>
  <b>Открытый нативный порт Grand Theft Auto: San Andreas (PC v1.0) для Nintendo Switch (HorizonOS / ARM64)</b><br>
  Собрано на C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code> и <code>OpenAL Soft</code> — на основе декомпиляции <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Release-v0.7.0%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.7.0 BETA">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Policy-100%25%20Free%20%7C%20BYOA-blue?style=for-the-badge" alt="Free & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Join%20Community-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Support-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Support on Tako">
  </a>
</p>

<p>
  <a href="#-скачивание-и-установка">Скачивание и установка</a> •
  <a href="#-текущий-статус-v070-beta">Статус</a> •
  <a href="#-архитектура-и-сборка-из-исходников">Сборка из исходников</a> •
  <a href="#-faq-по-поддержке-модов">FAQ по модам</a> •
  <a href="#-уведомление-об-антивирусах-и-контрольные-суммы-sha-256">SHA-256</a> •
  <a href="#-дорожная-карта">Дорожная карта</a> •
  <a href="#-сообщество-поддержка-и-благодарности">Благодарности</a> •
  <a href="#-лицензия">Лицензия</a>
</p>

</div>

---

> [!WARNING]
> **Отказ от ответственности, политика BYOA и борьба с пиратством**
> - **100% бесплатно, некоммерчески и с открытым исходным кодом (`GPL-3.0-or-later`):** Никогда не платите за CarlNX и не распространяйте его за плату или через монетизированные сокращатели ссылок.
> - **Строго BYOA (используйте собственные ресурсы):** В этом репозитории и в GitHub Releases нет никаких защищённых авторским правом файлов Rockstar Games / Take-Two Interactive, исполняемых файлов, `.nsp`-пакетов или `prod.keys`. Вы должны предоставить собственные легально полученные файлы **GTA: San Andreas PC v1.0**.
> - **Область поддержки:** Помощь по устранению неполадок предоставляется только для проверенных чистых установок PC v1.0. Пиратские или сильно модифицированные сборки используются на ваш страх и риск (**DWYOR**).
> - *«NX»* относится исключительно к **Nintendo Switch** (кодовому имени консоли Nintendo) и не связано с какими-либо другими группами.

> [!IMPORTANT]
> **Требуется режим Title Takeover:** Всегда удерживайте **`R`** при запуске любой установленной игры на Switch, чтобы открыть Homebrew Menu с **полным доступом к ОЗУ (Full RAM)**. **Режим Applet (Альбом) НЕ поддерживается.**

---

## ✨ Основные возможности (`v0.7.0 BETA`)

### Что нового в `v0.7.0 BETA`
- **Переработанное диагностическое логирование и отчёты о сбоях:** Неблокирующий 64 КБ логгер в ОЗУ на ядре 2 (устраняет периодические фризы каждые 10 с при записи на SD), безопасный для конфиденциальности отпечаток оборудования/эмулятора Switch, аудит конфигурации и путей при старте, полный перехват ошибок `stderr`/OpenAL/GL/пулов и дампы сбоев `__libnx_exception_handler` с относительными смещениями `addr2line` для `.nro` и 32 контрольными точками (*breadcrumbs*).
- **Восстановление вступительных видеороликов:** Лёгкое воспроизведение MPEG-1/MP2 через MIT-библиотеку [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) (`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`) для пользовательских `movies/Logo.mpg` и `movies/GTAtitles.mpg` с сохранением пропорций (чёрные полосы), защищённым от дрифта пропуском (150 мс, стики игнорируются), чистым выходом через HOME и однострочным BYOA-уведомлением при отсутствии файлов (проверено на Switch V2 на стоковых частотах с **0 пропущенных кадров**).
- **Стабильность кадров и улучшение звука:** Кэширование заголовков треков с SD для мини-игры лоурайдеров (**стабильные `30.0 FPS`** в 10 окнах против 16–17 FPS ранее; 503 281 вызов / 91 чтение с SD), неблокирующее переключение радио (**`openal main=0 ms`** против 1.3–1.4 с зависаний), нативная обёртка вывода OpenAL SDL **`48000 Hz`** для Switch, ускоренное чтение галереи камеры (`142–153 мс`, примерно в 6.5× быстрее прежних 1.1 с), профилирование `rq_wait` (подтверждено, что компиляция шейдеров при езде и телепортации занимает `0 ms`) и фильтрация сна/пробуждения (`>= 10 s` пишется как `[Lifecycle] Suspended`).
- **Нативная клавиатура чит-кодов PC и быстрый спавнер транспорта:** Ввод официальных читов PC v1.0 через C11 `libnx` `swkbd` (одна строка до 32 символов, антидребезг 250 мс, счётчик `TIMES_CHEATED`, введённый текст никогда не логируется), все **17 официальных читов на транспорт** + джетпак (исправлены Monster `556`, Hotring A/B `502`/`503` и Tanker с прицепом через `CCheat::TankerCheat()`), а также новая вкладка **`SPAWNER`** в меню отладки (`46` проверенных ID из `ModelIds.h`: мотоциклы включая BMX, популярные авто включая Patriot, авиация и лодки).
- **Публичный GUI-установщик для ПК (`v0.7.0`):** Обновлённый архив Windows `--onedir` `.zip` (`19.16 MiB`), ссылка на пожертвования **Tako** (Индонезия и мир: карты, QRIS, кошельки), замена нерабочей ссылки на старый даунгрейдер на открытый [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) (для лицензионных 1.01, 2.0 DVD, Steam, Rockstar Games Launcher) и обновлённое предупреждение о мошенничестве в `splash_nvidia_qr.jpeg`.

### Проверенная основа (из `v0.6.0 BETA` и ранее)
- **Двухколоночное меню отладки, читов и смены скинов (`L3 + R3`)** с живым предпросмотром, категориями `CCheat`, **спавнером педов и безопасной сменой скина** (`RESTORE CJ`) и сохранением в `settings.ini`.
- **Радио пешком («режим Walkman») и защита User Tracks** через вкладку **`AUDIO`** без лишних источников OpenAL, перенос радио при выходе/входе в транспорт (фоллбек `RS_POLICE_BAND`), защита от быстрого переключения и фикс краша/лимита FPS в `GetBeatInfo`.
- **Нативная поддержка сенсорного экрана в портативном режиме** (`hidGetTouchScreenStates()`) для главного меню и паузы, карты (перетаскивание, зум двумя пальцами, долгое нажатие для метки), меню отладки и пропуска заставки — строго отключено в обычном геймплее и док-режиме; курсор ПК скрыт.
- **Укреплённые очередь рендеринга, аудио и телеметрия:** Фикс переполнения кучи в `ES2Shader::Select()` (резерв 2 048 байт + динамический рост), фикс тишины в интерьерах, 2D радиальная мёртвая зона + переключатель `MODERN`/`PS2 CLASSIC`, нативная телеметрия C11 **SaltyNX / Status Monitor**, HD Rumble, иконки Switch **Kenney CC0** и локальное руководство по созданию NRO→NSP форвардера со своими ключами ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Текущий статус (`v0.7.0 BETA`)

| Компонент | Статус | Подробности |
| :--- | :---: | :--- |
| **Запуск и вывод изображения** | ✅ | Чистый запуск через Title Takeover; автомасштабирование **720p портатив / 1080p док**; нативные заставки RenderWare |
| **Вступительные видео (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Нативное воспроизведение через `pl_mpeg` (0 пропущенных кадров на Switch V2 сток; BYOA-фоллбек при отсутствии) |
| **Геймплей / Свободная игра и мини-игры** | ✅ | Стабильный `cdstream` (`pread` + мьютекс); фикс очереди рендера; **58–60 FPS** (лёгкий разгон) / **46–52 FPS в среднем** (сток); лоурайдеры **30.0 FPS**; галерея камеры **142–153 мс** |
| **Звук (SFX, диалоги и радио)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** из `audio/` PC v1.0; нативный вывод **`48000 Hz`**; неблокирующее переключение радио (`openal main=0 ms`) и фикс пауз в интерьерах |
| **Режим Walkman (радио пешком)** | ✅ | Переиспользует нативный поток радио (вкладка `AUDIO`), уступает эмбиенту в интерьерах, сохраняется в `settings.ini` |
| **Плеер пользовательских треков** | ✅ | `.mp3` (`dr_mp3` + таблица перемотки), `.ogg`, `.wav` в `user/User Tracks/`; защита от частого пропуска и фикс `GetBeatInfo` |
| **Сенсорный экран (портатив)** | ✅ | Нативный C11 `libnx` тач для меню, карты (перемещение/масштаб/метка) и отладки; курсор ПК скрыт; отключён в игре и доке |
| **Меню отладки, читов, скинов и спавна** | ✅ | **`L3 + R3`** — двухколоночный оверлей, нативная клавиатура `swkbd` для читов PC, 17 читов на транспорт + джетпак, **быстрый спавнер** (`46` ID), **спавн педов и смена скина** (`RESTORE CJ`) |
| **Сохранения / Загрузка и перезапись** | ✅ | Атомарные сохранения на `sdmc:/` — все **8 слотов PC v1.0** (`GTASAsf1..8.b`) и `settings.ini` (100% совместимость с PC v1.0) |
| **Управление, бой и вибрация** | ✅ | 2D радиальная мёртвая зона, переключение **`MODERN` / `PS2 CLASSIC`**, калиброванные аналоговые `ZL`/`ZR`, HD Rumble, иконки Switch и оружие с прицелом |
| **SaltyNX / Status Monitor** | ✅ | Живой FPS и разрешение (`720p`/`1080p`) в Status Monitor / Ultrahand прямо из `gta_sa.nro` (нужен SaltyNX ≥ 0.7.0) |
| **Диагностический логгер и сбои** | ✅ | Неблокирующий 64 КБ логгер на ядре 2 (`user/carlnx.log` / `carlnx.prev.log`), отпечаток железа/эмулятора, фильтр сна и смещения `addr2line` в `__libnx_exception_handler` |
| **GUI-установщик для ПК (`v0.7.0`)** | ✅ | Двуязычный **EN / ID** Windows `--onedir` `.zip` (`19.16 MiB`), метаданные PE, проверки PC v1.0 и 16 потоков (`>= 2.4 GB`), **Tako**, **Jetpack Downgrader**, анти-скам патчер `loadscs.txd` |
| **Визуальные эффекты PS2** | ✅ | Опциональный пакет ресурсов (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — без потери FPS |
| **Ручные моды и GXT** | ✅ | Поддерживаются моды с прямой заменой файлов (`gta3.img`, текстуры, данные, `.gxt`) |
| **CLEO и ModLoader (`CarlNX-Mods`)** | 🧪 | Разрабатывается в отдельном репозитории **`CarlNX-Mods`** (ASI Loader `CarlNX-ASI.nro`, изолированный ARM64 `CLEO5` и `ModLoader` совместно с **FuraHan**); оставляет чистым ванильный `gta_sa.nro`, используя `.symbols.txt` начиная с `v0.8.0+` |

---

## 🚀 Скачивание и установка

### Требования
- Nintendo Switch с прошивкой **Atmosphere CFW**
- Оригинальные файлы **GTA: San Andreas PC v1.0** (включая все 16 файлов `audio/streams`, `>= 2.4 GB`)
  - *У вас лицензионная версия 1.01, 2.0 DVD, Steam или Rockstar Games Launcher?* Используйте открытый патчер [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) (ссылка также есть в установщике).
- **Рекомендуемый накопитель:** карта **microSD класса A2** в формате **FAT32** для оптимальной скорости случайного чтения и стабильности HorizonOS
- *(Опционально)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand для живого FPS и разрешения (работает напрямую из `gta_sa.nro`)
- Официальные релизы распространяются только в виде **`.nro`** (не зависят от версии прошивки и ключей). Для ярлыка в HOME Menu используйте наше локальное руководство [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Вариант 1: GUI-установщик для ПК (рекомендуется — Windows)
1. Скачайте **`CarlNX_v0.7.0_BETA.zip`** из [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) и распакуйте архив. Внутри находятся **`gta_sa.nro`** и **`CarlNX_Installer_v0.7.0_win64.zip`**.
   - Распакуйте также **`CarlNX_Installer_v0.7.0_win64.zip`** и оставьте папку `_internal/` рядом с `CarlNX_Installer.exe` (не переносите `.exe` отдельно).
   - *Обновляетесь со старой версии CarlNX?* Просто замените `sdmc:/switch/CarlNX/gta_sa.nro` новым файлом — полная переустановка не требуется.
2. Запустите **`CarlNX_Installer.exe`** (поддерживает переключение языка **EN / ID**; автоматически находит `gta_sa.nro`, если он лежит рядом или в `switch/CarlNX/`).
3. Укажите папку с оригинальной **GTA: San Andreas PC v1.0** и целевую папку на SD-карте Switch (`sdmc:/switch/CarlNX/`).
   - *Примечание:* Установщик автоматически пропатчит скопированный `models/txd/loadscs.txd` на SD-карте, добавив водяной знак CarlNX, предупреждение о мошенничестве и QR-код сообщества (исходные файлы на ПК не изменяются).
4. *(Опционально)* Включите **визуальные эффекты PS2** и/или укажите папку с **MP3 User Tracks**.
5. Убедитесь, что `sdmc:/switch/CarlNX/gta_sa.nro` на месте, и запускайте **CarlNX** через **Title Takeover**!

<details>
<summary><b>Вариант 2: Ручная структура папок (нажмите, чтобы развернуть)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Бинарный файл homebrew CarlNX
├── anim/                    # [Обязательно] Из PC v1.0
├── audio/                   # [Обязательно] CONFIG, SFX, streams из PC v1.0
├── data/                    # [Обязательно] Из PC v1.0
├── models/                  # [Обязательно] Из PC v1.0
├── movies/                  # [Опционально] Logo.mpg и GTAtitles.mpg из PC v1.0 (pl_mpeg)
├── text/                    # [Обязательно] Из PC v1.0 (сюда кладутся языковые моды GXT)
└── user/
    ├── User Tracks/         # Пользовательская музыка .mp3 / .ogg / .wav
    ├── alsoft.ini           # Автосоздаваемый конфиг OpenAL Soft
    ├── settings.ini         # Автогенерируемый конфиг (управление, мёртвая зона, SaltyNX, Walkman)
    ├── carlnx.log           # Неблокирующий диагностический лог (ротация в carlnx.prev.log)
    ├── carlnx_install.log   # Создаётся установщиком CarlNX Installer
    └── GTASAsf1..8.b        # Слоты сохранений (совместимы с PC v1.0)
```

</details>

### Быстрое управление
- **`L3 + R3`**: Открыть / закрыть двухколоночное меню **отладки, читов, скинов, Walkman (`AUDIO`) и быстрого спавна (`SPAWNER`)**
  - Во вкладке **`PLAYER`** выберите **`Enter PC Cheat Code (Keyboard)`**, чтобы ввести официальный чит PC v1.0 через нативную клавиатуру Switch (`swkbd`)
- **Сенсорный экран (портатив)**: Нажатия в меню паузы/главном меню и ползунках; перетаскивание, щипок двумя пальцами для зума и долгое нажатие для метки на карте; выбор вкладок и прокрутка в меню отладки
- **Options → Controller Setup**: Переключение раскладок **`MODERN`** и **`PS2 CLASSIC`**, а также настройка **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Прицеливание / захват цели (с треугольным индикатором здоровья NPC) и огонь *(пешком, включая оружие с прицелом)*; аналоговый тормоз/задний ход и газ *(в транспорте)*
- **`L` / `R` / `A` (в транспорте)**: Взгляд влево (`L`), взгляд вправо (`R`), взгляд назад (`L + R`), ручной тормоз (`A`)

---

## 🏗️ Архитектура и сборка из исходников

CarlNX сохраняет совместимость с настольными платформами, изолируя код Nintendo Switch (`#ifdef __SWITCH__`) в отдельные слои:
- **Движок и ядро игры (`src/Game/`)**: Собирается строго с `-std=gnu++98` (как `sa_modern`), включая `CarlNXDebugMenu`, `CarlNXWalkman` и `CarlNXTouch`.
- **Изоляция HorizonOS C11 (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`)**: Изолирует заголовки `libnx`, запросы отпечатка железа, дампы сбоев `__libnx_exception_handler`, клавиатуру читов `swkbd` (`PortSwitchShowCheatKeyboard()`), обёртку `SDL_OpenAudioDevice` `48000 Hz`, вибрацию `HidVibrationDeviceHandle` HD Rumble, опрос тачскрина `hidGetTouchScreenStates()` и телеметрию SaltyNX за хуками `extern "C"` для избежания конфликтов ABI между C++98 и C11.
- **Графика, стриминг, видео и звук (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR с защищённым резервом очереди uniform и динамическим ростом), асинхронный `cdstream` на `pread` + мьютексе, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` для User Tracks и зафиксированная версия MIT `pl_mpeg` (`port/linux/movie/`) для заставок.
- **Открытый инструментарий BYOA (`tools/installer/`)**: Прозрачный для аудита установщик на Python (`CustomTkinter` + `Pillow`) в режиме `--onedir` (`build_public.ps1`, `version_info.txt`, `v0.7.0`, ссылки на Tako и Jetpack Downgrader) и патчер заставок RenderWare `.txd` (`carlnx_txd_patcher.py`).

### Кросс-компиляция `.nro` с помощью devkitPro (`devkitA64`)
Установите **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), затем выполните в оболочке devkitPro MSYS2 / Linux:

```bash
export PKG_CONFIG_LIBDIR=/opt/devkitpro/portlibs/switch/lib/pkgconfig

cmake -G "Unix Makefiles" -S port/linux -B build/switch   -DCMAKE_BUILD_TYPE=Release   -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake   -DGTASA_PORT_ARCH=aarch64   -DGTASA_PORT_VULKAN=off   -DGTASA_PORT_MOVIES=plmpeg   -DGTASA_PORT_AUDIO=openal   -DGTASA_PORT_USERTRACKS=drmp3   -DCARLNX_BETA_BUILD=ON   -DGTASA_NRO_VERSION=0.7.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Выходной файл: `build/switch/gta_sa.nro`. Стиль кода, работу с ветками и правила PR смотрите в [`CONTRIBUTING.md`](CONTRIBUTING.md).

---

## 🧩 FAQ по поддержке модов
- **Работают ли моды с ручной заменой файлов?**
  **Да.** Замены скинов/машин в `models/gta3.img`, правки текстур, данных и пользовательские языковые пакеты `.gxt` работают, если применить их к файлам PC v1.0 перед копированием на Switch. *(Тяжёлые сборки модов — DWYOR, обычно выдают около 38–45 FPS.)*
- **Поддерживаются ли CLEO и ModLoader (`.asi`)?**
  **В активном тестировании в отдельном репозитории (`CarlNX-Mods`).** Обычные Windows x86 `.asi`-плагины не могут запускаться напрямую на Switch, поэтому совместно с **FuraHan** разрабатываются нативные ARM64-порты **Ultimate ASI Loader** (`CarlNX-ASI.nro`), **CLEO5** (в песочнице папки CarlNX) и **ModLoader** в виде отдельного опционального лаунчера. Это сохраняет ванильный `gta_sa.nro` полностью чистым; начиная с `v0.8.0+`, релизы будут включать `gta_sa.elf.symbols.txt` для `CarlNX-Mods`, а опциональная интеграция в установщик начнётся в `v0.8.1`.

---

## 🛡️ Уведомление об антивирусах и контрольные суммы SHA-256

> [!NOTE]
> **О ложных срабатываниях `CarlNX_Installer`:** Начиная с `v0.5.0`, установщик для Windows собирается с **PyInstaller `--onedir --noupx`** в чистом архиве `.zip` с заполненными метаданными PE `FileVersionInfo` и очищенными нативными модулями. Поскольку это открытая сборка без платного сертификата подписи кода, пара агрессивных эвристических движков на VirusTotal всё ещё может отмечать `CarlNX_Installer.exe` (предыдущие сборки `v0.5.0` показывали **Undetected** в **SentinelOne Static ML**, `BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender` и `ClamAV`).
> Вы всегда можете проверить или запустить открытый исходный код на Python напрямую: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) и [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| Файл (`v0.7.0 BETA`) | Размер | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.7.0_BETA.zip` *(бандл)* | — | `a14f4d2809394383b99f16e000d314c50d87eaf81ae27063e2f683f519a22d78` |
| `CarlNX_Installer_v0.7.0_win64.zip` *(внутри бандла)* | `19.16 MiB` | `197cca5e22a486271a4da8b368c6045613cf1d3d7a8af987abb39b34be9d6604` |
| `CarlNX_Installer.exe` *(внутри ZIP установщика)* | `3.33 MB` | `2b0adefa85116c158b04c81cedb73e2d2363edac9e29676e06403526988734cf` |
| `gta_sa.nro` *(внутри бандла)* | `12.69 MiB` | `906b89bea579de592746ad36ee73f239b4ead4a9baa665d72e130d2f676a779f` |

---

## 🐞 Известные проблемы
- Редкие короткие подтормаживания при быстрой езде по Сан-Фиерро, вызванные загрузкой текстур (`textures=`) в Mesa/nouveau (профилирование `rq thread:` в `v0.7.0` подтвердило, что компиляция шейдеров занимает `0 ms/0`) — балансировка загрузки текстур запланирована на `v0.8.0`.
- Небольшая задержка первого аудиобуфера в фоновом потоке и редкие скачки `draws=` в кат-сценах / после выхода из сна отслеживаются в цикле стабилизации `v0.8.x`.

---

## 🛠️ Дорожная карта

### Актуальные и будущие релизы
- **`v0.8.0 BETA` (Управление, гироскоп и заморозка функций ванильной версии)**
  - [x] **Переназначение кнопок**: Отдельная настройка пешком и в транспорте с сохранением в `settings.ini` и динамическими иконками Switch
  - [x] **Опциональное прицеливание гироскопом**: C11 `libnx` шестиосевой датчик (`HidSixAxisSensorState`, выключен по умолчанию) для свободного прицеливания и оптики
  - [x] **Полировка ядра и пул буферов загрузки GLES**: Подтверждённые на реальном железе 58–60 FPS, кэш заголовков ритма и артефакт `gta_sa.elf.symbols.txt` для `CarlNX-Mods`
  - [ ] **Финальная синхронизация релиза**: Публикация исходников/тега и прикрепление пакета символов в GitHub Releases
- **`v0.8.1 BETA` (Функции сообщества, интеграция модов в установщик и QoL)**
  - [ ] **Выбор миссий**: Прямой переход к сюжетным миссиям из меню отладки
  - [ ] **Скины персонажей из кат-сцен / сюжета**: Расширение безопасной смены скинов сюжетными моделями (помимо обычных педов)
  - [ ] **Опциональная интеграция `CarlNX-Mods` в установщик**: Поддержка ASI Loader + изолированного CLEO5 + ModLoader в GUI-установщике (с проверкой `.symbols.txt`)
  - [ ] **Диагностика и хотфиксы**: Ротация из 5 файлов логов, меньше ложных предупреждений о недостающих файлах, чистка документации и фиксы после `v0.8.0`
- **`v0.8.2 BETA` (Доработка интерфейса и чистого завершения работы)**
  - [ ] **Полировка фронтенда и настроек**: Итеративные безопасные для C++98 улучшения меню и настроек экрана
  - [ ] **Укрепление остановки аудиопотока**: Проверенное на железе чистое завершение аудиопотока при выходе
  - [ ] **Фиксы стабильности ядра**: Дальнейшие улучшения надёжности памяти и стриминга
- **`v0.9.0 RC` (Релиз-кандидат 1 — заморозка перед 1.0)**
  - [ ] **Заморозка функций перед 1.0**: Финализация интерфейса/настроек и фиксация поведения ядра перед `v1.0.0`
  - [ ] **Полный прогон QA по сюжету и мини-играм**: Проверка на Switch V1/V2/Lite (сток и разгон), радио/Walkman, гироскопа и 100% совместимости сохранений PC v1.0
  - [ ] **Стабилизация ABI экосистемы модов**: Заморозка базовых символов/заголовков для `CarlNX-Mods` (`CarlNX-ASI.nro`, CLEO5, ModLoader)
- **`v0.9.1 RC` (Релиз-кандидат 2 — финальная полировка)**
  - [ ] **Фиксы регрессий и граничных случаев RC**: Устранение проблем, найденных в стресс-тестах `v0.9.0 RC`
  - [ ] **Финальная проверка установщика и сборок**: Сквозная валидация ванильной версии и опциональных сборок `CarlNX-Mods`
- **`v1.0.0 Stable` (Первый стабильный релиз и сопутствующая экосистема модов)**
  - [ ] **Стабильная база ванильного `gta_sa.nro`**: Готовый нативный порт для Switch со 100% совместимостью сохранений PC v1.0
  - [ ] **Официальный релиз `CarlNX-Mods`**: Изолированные нативные ARM64 **CLEO5**, **ModLoader** и **Ultimate ASI Loader** (`CarlNX-ASI.nro`) совместно с **FuraHan**
- **`v1.0.1` (Поддержка CJK / мультиязычность)**
  - [ ] Поддержка UTF-8/GBK в `CText` + динамический атлас TTF-шрифтов (`stb_truetype` / FreeType)
- **`v1.2.0` (Стиль меню PS2)**
  - [ ] Выборочный безопасный для C++98 бэкпорт **стиля меню PlayStation 2** + настроек дисплея с безопасными фоллбеками GXT
- **Долгосрочные исследования**
  - [ ] Оценка перехода на графический бэкенд **`deko3d`**, поддержка кодека **Opus** для User Tracks и развитие утилит `CarlNX-Mods`

<details>
<summary><b>Завершённые релизы (v0.2.0 – v0.7.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Фикс краша новой игры, запуск на реальном Switch, атомарные 8 слотов сохранений на `sdmc:/`, звук OpenAL Soft + Vorbis, User Tracks на `dr_mp3`, блокировка геймпада + иконки Kenney Switch, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: Нативный `libnx` HD Rumble, стабильная база `cdstream` (`pread` + мьютекс), фикс double-free в `CAETrackLoader`, чистый выход в `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Двуязычный (**EN / ID**) GUI-установщик Windows, опциональные **визуальные эффекты PS2**, двухколоночное меню **отладки и читов** (`L3 + R3`), треугольный индикатор здоровья NPC, поддержка локализаций GXT, стабильность в 8+ часовом стресс-тесте
- [x] **`v0.4.1 BETA`**: Фикс утечки ввода из меню отладки, разделение кнопок транспорта `R`/`A` с автомиграцией, фиксы подсказок в парикмахерских/тюнинге/ставках, стрельба с прицелом (`ZL` + `ZR`) и фикс звука быстрой стрельбы, единая версия `0.4.1` и ротация `carlnx.prev.log`, нативная заставка RenderWare и чёткий 1:1 QR через BYOA TXD-патчер, а также установщик `--noupx` с исправлением ложных срабатываний
- [x] **`v0.5.0 BETA`**: Фикс тихого подвисания ~2.8 с в интерьерах и логи имён радиостанций, конфиг `alsoft.ini` для OpenAL, таблица перемотки `dr_mp3`, 2D радиальная мёртвая зона и переключатель `MODERN`/`PS2 CLASSIC`, калибровка аналоговых `ZL`/`ZR`, нативный оверлей C11 **SaltyNX / Status Monitor** и установщик `--onedir` `.zip` с метаданными PE
- [x] **`v0.6.0 BETA`**: Переработка меню отладки/читов + спавнер педов и безопасная смена скина (`RESTORE CJ`), режим Walkman (радио пешком) + защита пропуска User Tracks и `GetBeatInfo`, нативная навигация тачскрином в портативе + скрытый курсор ПК, фикс переполнения очереди рендера `ES2Shader::Select()`, руководство по локальному NRO→NSP форвардеру и чистка старых бинарников
- [x] **`v0.7.0 BETA`**: Неблокирующее логирование на ядре 2 + отпечаток железа/эмулятора + смещения сбоев `__libnx_exception_handler`, заставки на `pl_mpeg` (0 пропущенных кадров), кэш заголовков ритма для 30.0 FPS в лоурайдерах + обёртка OpenAL `48000 Hz` + неблокирующее переключение радио + галерея камеры за 142–153 мс + фильтр сна, нативная клавиатура `swkbd` для читов PC + 17 читов на транспорт + вкладка `SPAWNER` (`46` ID) и публичный установщик `v0.7.0` (**Tako**, **Jetpack Downgrader**, анти-скам заставка)

</details>

---

## 🐛 Сообщения об ошибках
Открывая Issue по поводу сбоев, зависаний или проблем со звуком, пожалуйста, укажите:
1. Версию прошивки Switch / Atmosphere, данные карты microSD и профиль частот (сток или разгон).
2. Чёткие шаги для воспроизведения проблемы.
3. Ваш `carlnx.log` (и `carlnx.prev.log` + отчёт о сбое Atmosphère при краше), а также `carlnx_install.log` из `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Сообщество, поддержка и благодарности

Мы рады **бета-тестерам на реальном железе** и **разработчикам C++ / Switch Homebrew**! Перед открытием Pull Request прочитайте [`CONTRIBUTING.md`](CONTRIBUTING.md).

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Группа WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Канал WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Опциональное пожертвование (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — поддерживает платежи из **Индонезии и других стран** (карты, QRIS, электронные кошельки) *(100% добровольно — CarlNX всегда останется полностью бесплатным и открытым)*

### Благодарности
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Исходная C++-декомпиляция GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Инструментарий для разработки homebrew на Nintendo Switch
- **OpenAL Soft** — Звуковой бэкенд
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Однозаголовочный MIT-декодер MPEG-1/MP2 для вступительных роликов
- **[MasaGratoR](https://github.com/masagrator)** — Протокол SaltyNX и Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Иконки кнопок Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Однозаголовочный декодер MP3 для User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Открытый патчер-даунгрейдер до PC v1.0, рекомендуемый в установщике (внешняя ссылка, не входит в комплект)
- **Опциональные визуальные эффекты PS2** (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — *[TODO: добавьте точные названия 4 оригинальных модов, авторов и ссылки на источники]*
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Ведущий разработчик, порт для Nintendo Switch и поддержка
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Соразработчик и бета-тестирование (GInput, референс логирования из `Fura3DXPlus`, порт **`CarlNX-Mods`** ARM64 ASI Loader / CLEO5 / ModLoader)
- **Бета-тестеры и сообщество** — **Poro**, **Makiii**, **wwwwwe4331**, **Young Fellas**, **multifucctional**, **TwinFauza**, **StevensND** (референс оверлея SaltyNX), **Maulana Alif Ramadhan** (индонезийский GXT-мод, протестированный на CarlNX) и сообщество NS3DX+ / CarlNX
- **Claude** — ИИ-участник (портирование, архитектура, отладка и помощь с кодом)
- **Gemini** — ИИ-участник (отладка, анализ логов телеметрии, планирование релизов и документация)

---

## 📄 Лицензия

- Слой платформы Nintendo Switch **CarlNX (Project Ganton)** (`port/linux/`), скрипты сборки, инструменты установщика BYOA (`tools/installer/`) и документация:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Базовый движок (`sa_modern`)**:
  Основан на **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** и вкладе его участников.

Весь оригинальный исходный код и инструментарий в этом репозитории являются свободным программным обеспечением под лицензией **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — полный текст см. в файле [LICENSE](LICENSE).

Данная лицензия **не** распространяется и не предоставляет прав на:
- **Grand Theft Auto: San Andreas**: Все оригинальные исполняемые файлы, данные, аудио и ресурсы принадлежат Rockstar Games и Take-Two Interactive. В репозитории нет защищённых авторским правом файлов игры или ROM — **строго BYOA**.
- **Сторонние библиотеки, инструменты и ресурсы**: Библиотеки в `thirdparty/` и `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg` и др.), `devkitPro`/`libnx`, `OpenAL Soft`, иконки Switch **Kenney** (`CC0`) и внешние инструменты (такие как **Jetpack Downgrader**) остаются под своими соответствующими лицензиями.
