<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="Логотип CarlNX" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <a href="README_ZH.md">🇨🇳 中文</a> • <b>🇷🇺 Русский</b>
</p>

<p>
  <b>Открытый нативный порт Grand Theft Auto: San Andreas (PC v1.0) для Nintendo Switch (HorizonOS / ARM64)</b><br>
  Собран на C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code> и <code>OpenAL Soft</code> — на основе точной декомпиляции <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Релиз-v0.8.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.8.1 BETA">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/OTA%20Лаунчер-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/Лицензия-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Платформа-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Политика-100%25%20Бесплатно%20%7C%20BYOA-blue?style=for-the-badge" alt="Бесплатно и BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Сообщество-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Поддержать-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Поддержать на Tako">
  </a>
</p>

<p>
  <a href="#-скачивание-и-установка">Установка</a> •
  <a href="#-текущий-статус-v080-beta">Статус</a> •
  <a href="#-архитектура-и-сборка-из-исходников">Сборка</a> •
  <a href="#-faq-по-поддержке-модов">Моды FAQ</a> •
  <a href="#-антивирус-и-контрольные-суммы-sha-256">SHA-256</a> •
  <a href="#-дорожная-карта">Дорожная карта</a> •
  <a href="#-сообщество-поддержка-и-благодарности">Авторы</a> •
  <a href="#-лицензия">Лицензия</a>
</p>

</div>

---

> [!WARNING]
> **Отказ от ответственности, политика BYOA и антипиратство**
> - **100% БЕСПЛАТНО, некоммерческий проект с открытым исходным кодом (`GPL-3.0-or-later`):** Никогда не платите за CarlNX и не распространяйте его через платные ссылки или сокращатели.
> - **Строго BYOA (Bring Your Own Assets):** В этом репозитории и в GitHub Releases нет ни одного защищённого авторским правом файла Rockstar Games / Take-Two Interactive, исполняемых файлов игры, пакетов `.nsp` или `prod.keys`. Вы должны использовать собственные легально приобретённые файлы **GTA: San Andreas PC v1.0**.
> - **Поддержка:** Помощь по ошибкам оказывается только для проверенных чистых установок PC v1.0. Пиратские или сильно модифицированные сборки — строго **DWYOR** (на свой страх и риск).
> - *«NX»* относится исключительно к **Nintendo Switch** (кодовое имя консоли Nintendo) и не связано с какими-либо сторонними группами.

> [!IMPORTANT]
> **Обязателен режим Title Takeover (Full RAM):** Всегда удерживайте **`R`** при запуске любой установленной игры на Switch, чтобы открыть Homebrew Menu с **полным доступом к ОЗУ**. **Applet Mode (через Альбом) НЕ поддерживается.**

---

## ✨ Ключевые особенности (`v0.8.1 BETA`)

### Новое в `v0.8.1 BETA`
- **Правильный широкий экран 16:9:** HUD, радар, текст меню и карта паузы сохраняют форму 4:3 и больше не растягиваются. `WIDESCREEN` теперь включён по умолчанию; если его выключить, вернётся прежнее растягивание.
- **Расширенное Debug Menu (`L3 + R3`):** 101 сюжетная миссия, 31 сюжетный персонаж в качестве скина, интерьеры игры, 35 точек телепорта, **Freecam** и часы, которые следуют времени консоли. `Skip Mission` теперь называется `Cancel Mission`: этот пункт всегда завершал миссию провалом.
- **Более плавный стриминг:** При полном объёме RAM игра может использовать для стриминга до 128 МБ (раньше 50 МБ), а память удалённых текстур используется повторно. Увеличенный пул входов и выходов сохраняет формат сейвов PC v1.0.
- **Быстрый выход и безопасный запуск:** Выход из Title Takeover или форвардера ведёт прямо в HOME Menu меньше чем за секунду. Если не хватает файлов игры, их список выводится на экран вместо чёрного экрана.
- **Опциональная поддержка модов в ПК-установщике (ЭКСПЕРИМЕНТАЛЬНО):** ASI Loader, ModLoader и CLEO из отдельного пакета [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods). По умолчанию выключено.
- **Диагностика:** Хранятся пять последних логов, а запуск в эмуляторе определяется надёжнее. Передача данных в оверлей SaltyNX в новых установках теперь выключена по умолчанию.

### Из `v0.8.0 BETA`
- **Переназначение кнопок:** Раздельные настройки для ходьбы и транспорта в раскладках `MODERN` и `PS2 CLASSIC`; меняются прямо в игре, иконки Switch следуют вашей раскладке, всё сохраняется в `settings.ini`.
- **Опциональное прицеливание гироскопом:** Для свободного прицела и оптики (выключено по умолчанию), с настройкой чувствительности (`50–300%`) и инверсией оси Y. Ходьба, вождение и захват цели не затрагиваются.
- **Пул буферов загрузки текстур:** Повторно использует буферы Mesa размером до 64 КБ, уменьшая подёргивания при стриминге и переходах между зонами.
- **Исправления контроллеров и жизненного цикла:** Отключённый контроллер отпускает свои кнопки, при потере всех контроллеров игра ставится на паузу, а сворачивание через HOME и выход обрабатываются аккуратнее.
- **Исправления смены скинов и звука:** Смена скина в приседе больше не блокирует движение, а декодирование корректно останавливается в конце трека.

### Из `v0.7.0 BETA`
- **Переработанная диагностика и отчёты о сбоях:** Неблокирующий RAM-логгер на 64 КБ на 2-м ядре (устраняет периодические фризы сброса на SD каждые 10 сек), безопасный для приватности отпечаток железа/эмулятора, аудит конфига и путей при запуске, полный захват ошибок `stderr`/OpenAL/GL/пулов и дампы сбоев `__libnx_exception_handler` со смещениями `addr2line` относительно `.nro` и 32 хлебными крошками.
- **Восстановление вступительных видеороликов:** Лёгкое воспроизведение MPEG-1/MP2 через MIT-библиотеку [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) (`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`) для пользовательских `movies/Logo.mpg` и `movies/GTAtitles.mpg` с сохранением пропорций, защитой пропуска по отпусканию кнопки 150 мс (стики игнорируются), чистым завершением по кнопке HOME и безопасным BYOA-фоллбэком при отсутствии файлов (проверено на Switch V2 со стоковыми частотами в портативе — **0 пропущенных кадров**).
- **Плавность кадров и звук:** Кэширование заголовков ритм-треков с SD для мини-игры лоурайдеров (**стабильные `30.0 FPS`** против 16–17 FPS ранее; 503 281 вызов / 91 чтение SD), неблокирующее переключение радиостанций (**`openal main=0 ms`** вместо зависаний 1,3–1,4 с), нативный вывод OpenAL SDL **`48000 Гц`**, мгновенное чтение снимков камеры (`142–153 мс`, ~6,5× быстрее прежних 1,1 с), профилирование `rq_wait` (подтверждено `0 мс` на компиляцию шейдеров при езде и телепортах) и фильтрация дельты сна/пробуждения (`>= 10 s` как `[Lifecycle] Suspended`).
- **Нативная клавиатура читов PC и быстрый спавнер транспорта:** Ввод официальных чит-кодов PC v1.0 через C11 `libnx` `swkbd` (32 символа в одну строку, задержка 250 мс после закрытия, отклик `TIMES_CHEATED`, введённый текст никогда не пишется в лог), все **17 официальных читов на транспорт PC** + Джетпак (исправлены Monster `556`, Hotring A/B `502`/`503` и Tanker с прицепом через `CCheat::TankerCheat()`), а также новая вкладка **`SPAWNER`** в Debug Menu (`46` проверенных ID из `ModelIds.h`: мотоциклы вкл. BMX, популярные авто вкл. Patriot, авиация и лодки).
- **Публичный ПК-установщик с GUI (`v0.7.0`):** Обновлённый Windows `--onedir` `.zip` (`15.61 МиБ`), ссылка поддержки **Tako** (Индонезия и международные карты, QRIS, кошельки), замена мёртвой ссылки даунгрейдера на открытый патч-инструмент [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) (лицензионные 1.01, 2.0 DVD, Steam, Rockstar Games Launcher) и обновлённое анти-скам предупреждение в `splash_nvidia_qr.jpeg`.

### Лаунчер-компаньон и проверенная база
- **OTA-обновления без ПК ([`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)):** Открытый Switch-лаунчер в стиле PS4 с автообновлением по Wi-Fi и проверкой SHA-256 для проектов Project Ganton. Обновляет `gta_sa.nro` с атомарной заменой и автооткатом — строго BYOA (файлы игры и сохранения не затрагиваются).
- **Двухколоночное меню отладки, читов и смены скинов (`L3 + R3`)** с живым предпросмотром, категориями `CCheat`, **спавнером педов и безопасной сменой скина игрока** (`RESTORE CJ`) и сохранением в `settings.ini`.
- **Радио пешком («Walkman Mode») и улучшенный User Track Player** через вкладку **`AUDIO`** без лишних источников OpenAL, перенос станции в транспорт (фоллбэк `RS_POLICE_BAND`), защита от быстрого переключения и исправление вылетов/FPS в `GetBeatInfo`.
- **Нативное сенсорное управление в портативном режиме** (`hidGetTouchScreenStates()`) в меню паузы/главном меню, на карте (перетаскивание, зум двумя пальцами, маркер долгим нажатием), в Debug Menu и для пропуска интро — строго отключено в обычном геймплее и док-станции, курсор ПК скрыт.
- **Усиленная очередь рендера, звук и телеметрия:** Исправление переполнения кучи `ES2Shader::Select()` (резерв 2 048 байт + динамический рост), исправление тишины в интерьерах, 2D радиальная мёртвая зона + раскладки `MODERN`/`PS2 CLASSIC`, нативная C11-телеметрия **SaltyNX / Status Monitor**, HD Rumble, иконки Switch **Kenney CC0** и локальное руководство по созданию NSP-форвардера со своими ключами ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Текущий статус (`v0.8.1 BETA`)

| Компонент | Статус | Подробности |
| :--- | :---: | :--- |
| **Запуск и вывод видео** | ✅ | Чистый запуск через Title Takeover; авто-масштаб **720p портатив / 1080p док**; HUD, меню и карта сохраняют форму на 16:9; нативные заставки RenderWare |
| **Вступительные ролики (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Нативное воспроизведение через `pl_mpeg` (0 пропусков кадров на стоке Switch V2; BYOA-фоллбэк при отсутствии) |
| **Геймплей, открытый мир и мини-игры** | ✅ | Стабильный `cdstream` (`pread` + mutex); исправлен буфер рендера; **58–60 FPS** (лёгкий разгон) / **46–52 FPS в среднем** (сток); лоурайдеры ровно **30.0 FPS**; камера **142–153 мс** |
| **Звук (эффекты, диалоги и радио)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** из `audio/` PC v1.0; нативный вывод **`48000 Гц`**; неблокирующее радио (`openal main=0 ms`) и исправленные паузы в интерьерах |
| **Walkman Mode (радио пешком)** | ✅ | Переиспользует нативный поток радио пешком (вкладка `AUDIO`), уступает эмбиенту интерьеров, сохраняется в `settings.ini` |
| **User Track Player** | ✅ | `.mp3` (`dr_mp3` + таблица перемотки), `.ogg`, `.wav` в `user/User Tracks/`; защита при частом переключении и фикс `GetBeatInfo` |
| **Сенсорный экран (портатив)** | ✅ | Нативный тач C11 `libnx` в меню, на карте (перетаскивание/зум/маркер) и в Debug Menu; курсор скрыт; отключён в игре и доке |
| **Debug, читы, скины и спавнер** | ✅ | **`L3 + R3`** — 2 колонки, клавиатура PC-читов `swkbd`, 17 читов на транспорт + Джетпак, **Quick Spawner** (`46` ID), **Ped Spawner и Safe Skin Changer** (`RESTORE CJ`), **выбор миссий** (101), сюжетные персонажи (31), **интерьеры**, 35 точек телепорта и **Freecam** |
| **Сохранения и загрузка** | ✅ | Атомарная запись на `sdmc:/` — все **8 слотов PC v1.0** (`GTASAsf1..8.b`) и `settings.ini` (100% совместимость с PC v1.0) |
| **Управление, стрельба и вибрация** | ✅ | 2D радиальная мёртвая зона, **`MODERN` / `PS2 CLASSIC`**, откалиброванные аналоговые `ZL`/`ZR`, HD Rumble, иконки Switch и оружие с прицелом, переназначение кнопок и опциональный гироскоп |
| **SaltyNX / Status Monitor** | ✅ | Живой FPS и разрешение (`720p`/`1080p`) в Status Monitor / Ultrahand прямо из `gta_sa.nro` (требуется SaltyNX ≥ 0.7.0 и `SaltyNXOverlay=1` в `settings.ini`; с `v0.8.1` по умолчанию выключено) |
| **Диагностика и отчёты о сбоях** | ✅ | Неблокирующий логгер 64 КБ на 2-м ядре (`user/carlnx.log` / `carlnx.prev.log`, хранятся пять логов), отпечаток железа, фильтр сна и `addr2line` в `__libnx_exception_handler` |
| **ПК-установщик (`v0.8.1`)** | ✅ | Двуязычный **EN / ID** Windows `--onedir` `.zip` (`19.08 МиБ`), метаданные PE, проверка PC v1.0 и 16 потоков (`>= 2.4 ГБ`), **Tako**, **Jetpack Downgrader**, анти-скам патчер `loadscs.txd`, опциональная установка `CarlNX-Mods` |
| **OTA-автообновление (`GantonLauncher`)** | ✅ | Нативный Switch-лаунчер ([`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)) для обновлений `.nro` по Wi-Fi с проверкой SHA-256 без ПК |
| **Визуальные эффекты PS2** | ✅ | Опциональный пакет чистых ассетов (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — без потери FPS |
| **Ручные моды и GXT** | ✅ | Поддерживаются прямые замены файлов (`gta3.img`, текстуры, данные, русификаторы `.gxt`) |
| **CLEO и ModLoader (`CarlNX-Mods`)** | 🧪 | **ЭКСПЕРИМЕНТАЛЬНО**, опционально, по умолчанию выключено. Отдельный пакет [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) (ASI Loader `CarlNX-ASI.nro`, изолированный ARM64 `CLEO5` и `ModLoader` совместно с **FuraHan**), который может установить ПК-установщик; ванильный `gta_sa.nro` остаётся чистым |

---

## 🚀 Скачивание и установка

### Требования
- Nintendo Switch с прошивкой **Atmosphere CFW**
- Оригинальные файлы **GTA: San Andreas PC v1.0** (включая все 16 файлов `audio/streams`, `>= 2.4 ГБ`)
  - *У вас лицензионная копия 1.01, 2.0 DVD, Steam или Rockstar Games Launcher?* Используйте открытый патч-даунгрейдер [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) (ссылка также есть в установщике).
- **Рекомендуемая память:** карта **microSD класса A2** в формате **FAT32** для максимальной скорости потоковой подгрузки и стабильности HorizonOS
- *(Опционально)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand для отображения FPS и разрешения (укажите `SaltyNXOverlay=1` в `settings.ini`)
- Официальные релизы распространяются только в виде **`.nro`** (не зависят от прошивки и ключей). Если нужен ярлык в меню HOME, используйте локальное руководство со своими ключами: [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Вариант 1: ПК-установщик с GUI (рекомендуется для первой установки — Windows)
1. Скачайте **`CarlNX_v0.8.1_BETA.zip`** со страницы [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) и распакуйте архив. Внутри находятся **`gta_sa.nro`**, **`gta_sa.elf.symbols.txt`** (нужен только для модов) и **`CarlNX_Installer_v0.8.1_win64.zip`**.
   - Распакуйте **`CarlNX_Installer_v0.8.1_win64.zip`** и оставьте папку `_internal/` рядом с `CarlNX_Installer.exe` (не переносите `.exe` отдельно).
   - *Обновляетесь со старой версии CarlNX?* Просто замените `sdmc:/switch/CarlNX/gta_sa.nro` новым файлом (или используйте **Вариант 2: GantonLauncher**); полная переустановка не требуется.
2. Запустите **`CarlNX_Installer.exe`** (переключение языка **EN / ID**; автопоиск `gta_sa.nro` рядом с папкой или в `switch/CarlNX/`).
3. Укажите папку с оригинальной **GTA: San Andreas PC v1.0** и целевую папку на SD-карте Switch (`sdmc:/switch/CarlNX/`).
   - *Примечание:* установщик автоматически патчит скопированный на SD-карту `models/txd/loadscs.txd`, добавляя заставку CarlNX, предупреждение против мошенников и QR сообщества 1:1 (исходные файлы на ПК не изменяются).
4. *(Опционально)* Включите **PS2 Visual Effects** и/или укажите папку с **MP3 User Tracks**.
   - *(ЭКСПЕРИМЕНТАЛЬНО)* Для модов распакуйте **`CarlNX-Mods_v0.8.1.zip`** из [**релизов CarlNX-Mods**](https://github.com/Holymagi/CarlNX-Mods/releases) рядом с папкой установщика, сделайте копию `switch/CarlNX/user/` и отметьте **Install CarlNX-Mods**. Затем запускайте **CarlNX (mods)**; обычная иконка CarlNX по-прежнему запускает игру без модов.
5. Убедитесь, что `sdmc:/switch/CarlNX/gta_sa.nro` на месте, и запустите **CarlNX** через **Title Takeover**!

### Вариант 2: Обновление прямо на Switch без ПК (`GantonLauncher`)
После первичной установки ресурсов PC v1.0 на microSD подключать Switch к ПК для обновлений `gta_sa.nro` больше не нужно:
1. Скачайте **`GantonLauncher.nro`** со страницы [**релизов Holymagi/GantonLauncher**](https://github.com/Holymagi/GantonLauncher/releases).
2. Скопируйте файл в `sdmc:/switch/GantonLauncher/GantonLauncher.nro` (через ПК, телефон по FTP/FTPD или OTG-кардридер).
3. Откройте **GantonLauncher** через **Title Takeover (Full RAM)**, подключитесь к Wi-Fi и нажмите **`X` (CHECK UPDATE)** для безопасной загрузки и установки обновлений с проверкой SHA-256 без риска для ассетов и сохранений.

<details>
<summary><b>Вариант 3: Ручная структура папок (нажмите, чтобы раскрыть)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Исполняемый homebrew-файл CarlNX
├── gta_sa.elf.symbols.txt   # [Только для модов] Из того же релиза, что и gta_sa.nro
├── anim/                    # [Обязательно] Из PC v1.0
├── audio/                   # [Обязательно] CONFIG, SFX, streams из PC v1.0
├── data/                    # [Обязательно] Из PC v1.0
├── models/                  # [Обязательно] Из PC v1.0
├── movies/                  # [Опционально] Logo.mpg и GTAtitles.mpg из PC v1.0 (нативный pl_mpeg)
├── text/                    # [Обязательно] Из PC v1.0 (сюда ставятся переводы GXT)
├── carlnx_install.log       # Создаётся установщиком CarlNX
└── user/
    ├── Gallery/             # Снимки внутриигровой камеры
    ├── User Tracks/         # Своя музыка .mp3 / .ogg / .wav
    ├── alsoft.ini           # Автосоздаваемый конфиг OpenAL Soft
    ├── settings.ini         # Автонастройки (управление, мёртвая зона, SaltyNX, Walkman, Debug)
    ├── carlnx.log           # Неблокирующий диагностический лог (более старые: carlnx.prev.log, carlnx.prev2-4.log)
    └── GTASAsf1..8.b        # Слоты сохранений (совместимы с PC v1.0)
```

</details>

### Быстрое управление
- **`L3 + R3`**: Открыть / закрыть 2-колоночное **меню отладки, читов, скинов, Walkman (`AUDIO`) и быстрого спавна (`SPAWNER`)**
  - Во вкладке **`PLAYER`**: выберите **`Enter PC Cheat Code (Keyboard)`** для ввода официальных PC-читов через клавиатуру Switch (`swkbd`)
- **Сенсорный экран (портатив)**: касания в меню паузы/главном меню и ползунках; перетаскивание карты, зум двумя пальцами, долгое нажатие для метки; прокрутка и выбор в Debug Menu
- **Options → Controller Setup**: переключение раскладок **`MODERN`** / **`PS2 CLASSIC`** и настройка **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **Options → Controller Setup → Redefine Controls**: раздельное переназначение кнопок для ходьбы и транспорта
- **Options → Controller Setup → Joypad Settings**: включение **`GYRO AIMING`** и настройка **`GYRO SENSITIVITY`** / **`GYRO INVERT Y`**
- **`ZL` / `ZR`**: Прицеливание / захват цели (с 3-треугольным индикатором здоровья NPC) и стрельба *(пешком, вкл. оптику)*; аналоговый тормоз/задний ход и газ *(в транспорте)*
- **`L` / `R` / `A` (в транспорте)**: Взгляд влево (`L`), вправо (`R`), назад (`L + R`), ручной тормоз (`A`)

---

## 🏗️ Архитектура и сборка из исходников

CarlNX сохраняет совместимость с десктопным апстримом, изолируя код Nintendo Switch (`#ifdef __SWITCH__`) в аккуратных платформенных слоях:
- **Ядро движка и игры (`src/Game/`):** Компилируется строго в режиме `-std=gnu++98` (как в `sa_modern`), включая `CarlNXDebugMenu`, `CarlNXWalkman` и `CarlNXTouch`.
- **Изоляция HorizonOS C11 (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`):** Выносит заголовки `libnx`, опрос железа, дампы `__libnx_exception_handler`, клавиатуру читов `swkbd` (`PortSwitchShowCheatKeyboard()`), обёртку `SDL_OpenAudioDevice` `48000 Гц`, HD Rumble `HidVibrationDeviceHandle`, опрос сенсора `hidGetTouchScreenStates()` и IPC/shared-memory SaltyNX за интерфейс `extern "C"` во избежание конфликтов ABI между C++98 и C11.
- **Графика, стриминг, видео и звук (`port/linux/`):** SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR с усиленным резервированием и динамическим ростом буфера uniform), асинхронный `cdstream` (`pread` + mutex), OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` для User Tracks и зафиксированный MIT `pl_mpeg` (`port/linux/movie/`) для вступительных роликов.
- **Открытые BYOA-инструменты (`tools/installer/`):** Проверяемый Python-установщик (`CustomTkinter` + `Pillow`) `--onedir` (`build_public.ps1`, `version_info.txt`, `v0.8.1`, ссылки Tako и Jetpack Downgrader) и патчер RenderWare `.txd` (`carlnx_txd_patcher.py`).

### Кросс-компиляция `.nro` с devkitPro (`devkitA64`)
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
  -DGTASA_NRO_VERSION=0.8.1

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Итоговый бинарник: `build/switch/gta_sa.nro`. Правила оформления кода, веток и PR см. в [`CONTRIBUTING.md`](CONTRIBUTING.md).

---

## 🧩 FAQ по поддержке модов
- **Работают ли ручные моды с заменой файлов?**
  **Да.** Замены скинов/машин в `models/gta3.img`, правки текстур, конфигов и пользовательские `.gxt`-переводы работают, если применить их к файлам PC v1.0 перед копированием на Switch. *(Тяжёлые сборки — DWYOR, обычно выдают около 38–45 FPS.)*
- **Поддерживаются ли CLEO и ModLoader (`.asi`)?**
  **Да, как опциональное ЭКСПЕРИМЕНТАЛЬНОЕ дополнение.** Обычные Windows x86 `.asi`-плагины не работают на Switch, поэтому в отдельном репозитории [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) есть нативные ARM64-порты **Ultimate ASI Loader** (`CarlNX-ASI.nro`), **CLEO5** (с песочницей, ограниченной папкой CarlNX) и **ModLoader**, созданные совместно с **FuraHan**. Начиная с `v0.8.1` их может установить ПК-установщик (см. **Вариант 1**). Сначала сделайте копию сохранений. Пакет работает только с `gta_sa.nro` и `gta_sa.elf.symbols.txt` того релиза, для которого он собран.

---

## 🛡️ Антивирус и контрольные суммы SHA-256

> [!NOTE]
> **О ложных срабатываниях `CarlNX_Installer`:** Начиная с `v0.5.0`, установщик для Windows собирается через **PyInstaller `--onedir --noupx`** в чистом `.zip`-архиве с заполненными PE-метаданными `FileVersionInfo` и очищенными модулями. Поскольку это открытая сборка без платного сертификата цифровой подписи, пара агрессивных эвристик на VirusTotal всё ещё может отмечать `CarlNX_Installer.exe` (предыдущие сборки `v0.5.0` показывали **Undetected** в **SentinelOne Static ML** и у ведущих вендоров: `BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, `ClamAV`).
> Вы всегда можете проверить или запустить открытый исходный код Python напрямую: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) и [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| Файл (`v0.8.1 BETA`) | Размер | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *(общий архив)* | `25.74 MiB` | `ce15a707d2d90f6e595dcab6a5691375d77a1b1944b5d16466af12e34105016c` |
| `CarlNX_Installer_v0.8.1_win64.zip` *(внутри архива)* | `19.08 MiB` | `74e1375c80a8c3466abbc86ed23bdf10d8dc0f5db2fd3cdd94f41d96214fbb51` |
| `CarlNX_Installer.exe` *(внутри ZIP установщика)* | `3.36 MiB` | `29b50efffe9fbd76f978cabdad0f0579edbf771bd2abde4fa5072e37cbde891b` |
| `gta_sa.nro` *(внутри архива)* | `12.77 MiB` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *(внутри архива, для модов)* | `2.78 MiB` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

---

## 🐞 Известные проблемы
- Редкие короткие подёргивания при быстрых телепортах или высокой скорости езды в Сан-Фиерро из-за загрузки текстур и буферов в Mesa/nouveau (профилирование `rq thread:` подтвердило `0 ms/0` на компиляцию шейдеров при езде и телепортах) — уменьшены пулом буферов из `v0.8.0`, а также повторным использованием текстур и увеличенным бюджетом стриминга в `v0.8.1`.
- Небольшая задержка первого буфера фонового аудио и редкие всплески `draws=` в катсценах / после выхода из сна отслеживаются в цикле стабилизации `v0.8.x`.
- Если взорвать авиалайнер через Debug Menu во время катсцены с полётом, HUD и кнопка Start могут остаться заблокированными, пока их не сбросит другая активность (например, тир).
- `CarlNX-Mods` — экспериментальная функция: игра может вылететь, сохранение может повредиться, а частота кадров может быть ниже, чем без модов.

---

## 🛠️ Дорожная карта

### Текущие и предстоящие релизы
- **`v0.8.0 BETA` (Управление, гироскоп и заморозка ванильных функций)**
  - [x] **Переназначение кнопок**: раздельные настройки для ходьбы и транспорта с сохранением в `settings.ini` и динамическими иконками Switch
  - [x] **Опциональное прицеливание гироскопом**: 6-осевой датчик C11 `libnx` (`HidSixAxisSensorState`, выключен по умолчанию) для свободного прицела и оптики
  - [x] **Полировка ядра и GLES Upload Buffer Pool**: проверенная на реальных Switch V1/V2 в многочасовых сессиях плавность 58–60 FPS, кэш ритм-заголовков и файл символов `gta_sa.elf.symbols.txt` для `CarlNX-Mods`
  - [x] **Финальная синхронизация релиза**: публикация исходников/тега по GPL-3.0 + прикрепление отдельного `gta_sa.nro` (для OTA через `GantonLauncher`) и `.symbols.txt` в GitHub Releases
- **`v0.8.1 BETA` (Фикс широкого экрана, стабильность, запросы сообщества и установщик модов)**
  - [x] **Аудит памяти и стриминга**: увеличенный пул `CEntryExit` (формат сейвов PC v1.0 не изменён), бюджет стриминга до 128 МБ, повторное использование текстур и увеличенный GLES-пул загрузки
  - [x] **Полноценный Widescreen Fix (HUD и радар 16:9)**: корректное масштабирование HUD, радара, иконок оружия и шрифтов на экране 16:9 Switch
  - [x] **Выбор миссий и сюжетные/катсценные скины**: переход к сюжетным миссиям из Debug Menu и расширение Safe Skin Changer моделями сюжетных персонажей
  - [x] **Опциональная интеграция `CarlNX-Mods` и OTA**: включение опции ASI Loader + изолированного CLEO5 + ModLoader в ПК-установщике (с проверкой `.symbols.txt`) и публикация чистого `.nro` для обновлений через `GantonLauncher`
  - [x] **Диагностика и исправления**: ротация 5 файлов лога, сокращение ложных предупреждений об отсутствующих файлах, полировка логов сохранений и хотфиксы после `v0.8.0`
- **`v0.8.2 BETA` (Полировка интерфейса и безопасное завершение)**
  - [ ] **Чистое завершение аудиотреда**: проверенная на реальном железе корректная остановка звукового потока при выходе
  - [ ] **Стабилизация ядра и меню**: безопасные для C++98 улучшения настроек, интерфейса и потоковой подгрузки
- **`v0.9.0 RC` (Release Candidate 1 — заморозка перед 1.0)**
  - [ ] **Заморозка функций перед 1.0**: фиксация поведения ванильного порта
  - [ ] **Полный проход сюжета и мини-игр (QA)**: тестирование на Switch V1/V2/Lite (сток и разгон), радио/Walkman, гироскопа, Widescreen Fix и 100% совместимости сейвов PC v1.0
  - [ ] **Стабилизация ABI для модов**: фиксация базовых символов и заголовков для `CarlNX-Mods` (`CarlNX-ASI.nro`, CLEO5, ModLoader)
- **`v0.9.1 RC` (Release Candidate 2 — финальная полировка)**
  - [ ] **Исправление регрессий RC**: устранение финальных недочётов после стресс-тестов `v0.9.0 RC`
  - [ ] **Финальная проверка установщика и релизов**: сквозная проверка ванильных и опциональных сборок `CarlNX-Mods` перед стабильным релизом
- **`v1.0.0 Stable` (Первый стабильный релиз и экосистема модов)**
  - [ ] **Стабильный ванильный `gta_sa.nro`**: готовый нативный порт для Switch со 100% совместимостью сохранений PC v1.0
  - [ ] **Официальный релиз `CarlNX-Mods`**: нативные ARM64-версии **CLEO5** (с песочницей), **ModLoader** и **Ultimate ASI Loader** (`CarlNX-ASI.nro`) совместно с **FuraHan**
- **`v1.0.1` (Поддержка CJK и мультиязычных шрифтов)**
  - [ ] Поддержка UTF-8/GBK в `CText` + динамический TTF-атлас шрифтов (`stb_truetype` / FreeType)
- **`v1.2.0` (Стиль меню PS2)**
  - [ ] Аккуратный C++98-совместимый бэкпорт **стиля меню PlayStation 2** и настроек дисплея с безопасными GXT-фоллбэками
- **Долгосрочные исследования**
  - [ ] Оценка перехода на графический бэкенд **`deko3d`**, поддержка кодека **Opus** в User Tracks и развитие инструментов `CarlNX-Mods`

<details>
<summary><b>Завершённые релизы (v0.2.0 – v0.7.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Исправление вылета New Game, запуск на реальном Switch, атомарные 8 слотов сохранений `sdmc:/`, звук OpenAL Soft + Vorbis, `dr_mp3` User Tracks, привязка геймпада + иконки Kenney Switch, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: Нативный HD Rumble `libnx`, стабильный `cdstream` (`pread` + mutex), исправление double-free в `CAETrackLoader`, чистый выход в `hbmenu` / меню HOME
- [x] **`v0.4.0 BETA`**: Двуязычный (**EN / ID**) ПК-установщик, опциональный пакет чистых ассетов **PS2 Visual Effects**, 2-колоночное **меню отладки и читов** (`L3 + R3`), 3-треугольный индикатор здоровья при захвате цели, поддержка GXT-локализации, стабильность 8+ часов
- [x] **`v0.4.1 BETA`**: Исправление протечки ввода в Debug Menu, разделение кнопок `R`/`A` в транспорте с автомиграцией, фикс подсказок парикмахерских/тюнинга/ставок, стрельба из оптики (`ZL` + `ZR`) и фикс звука быстрой стрельбы, единая версия `0.4.1` и ротация `carlnx.prev.log`, нативная заставка RenderWare и чёткий QR 1:1 через BYOA TXD-патчер, установщик `--noupx`
- [x] **`v0.5.0 BETA`**: Исправление ~2,8 с задержки в тихих интерьерах и логов радио, конфиг OpenAL `alsoft.ini`, таблица перемотки `dr_mp3`, 2D радиальная мёртвая зона и раскладки `MODERN`/`PS2 CLASSIC`, калибровка `ZL`/`ZR`, нативный оверлей C11 **SaltyNX / Status Monitor** и установщик `--onedir` `.zip` с PE-метаданными
- [x] **`v0.6.0 BETA`**: Переработка Debug/Cheat Menu + Ped Spawner и Safe Skin Changer (`RESTORE CJ`), Walkman Mode (радио пешком) + защита переключения User Tracks и фикс `GetBeatInfo`, нативное сенсорное управление в портативе + скрытый курсор ПК, фикс переполнения кучи `ES2Shader::Select()`, руководство по локальному NSP-форвардеру со своими ключами
- [x] **`v0.7.0 BETA`**: Неблокирующий логгер на 2-м ядре + отпечаток железа + смещения `__libnx_exception_handler`, видеоролики `pl_mpeg` (0 пропусков), кэш ритм-треков 30.0 FPS + обёртка OpenAL `48000 Гц` + неблокирующее радио + камера 142–153 мс + фильтр сна, нативная клавиатура читов `swkbd` + 17 читов на транспорт + вкладка `SPAWNER` (`46` ID) и публичный установщик `v0.7.0` (**Tako**, **Jetpack Downgrader**, анти-скам заставка)

</details>

---

## 🐛 Сообщения об ошибках
Открывая Issue по поводу вылетов, зависаний или проблем со звуком, пожалуйста, укажите:
1. Версию прошивки Switch / Atmosphere, модель microSD-карты и профиль частот (сток или разгон).
2. Чёткие шаги для воспроизведения проблемы.
3. Файлы `carlnx.log` (а при вылете также `carlnx.prev.log` и отчёт сбоя Atmosphère) из `sdmc:/switch/CarlNX/user/`, а также `carlnx_install.log` из `sdmc:/switch/CarlNX/`.

---

## 🤝 Сообщество, поддержка и благодарности

Мы рады **бета-тестерам на реальном железе** и **разработчикам C++ / Switch Homebrew**! Перед созданием Pull Request ознакомьтесь с [`CONTRIBUTING.md`](CONTRIBUTING.md).

- **OTA-лаунчер (`GantonLauncher`)**: [https://github.com/Holymagi/GantonLauncher](https://github.com/Holymagi/GantonLauncher)
- **Discord** *(Ganton Project / NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Группа WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Канал WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Добровольная поддержка (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — поддерживает платежи из **Индонезии и других стран** (банковские карты, QRIS, электронные кошельки) *(100% добровольно — CarlNX всегда останется бесплатным и открытым)*

### Благодарности
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — апстрим-декомпиляция GTA: San Andreas PC v1.0 на C++
- **devkitPro / libnx** — инструментарий разработки homebrew для Nintendo Switch
- **OpenAL Soft** — звуковой бэкенд
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — однофайловый MIT-декодер MPEG-1/MP2 для вступительных роликов
- **[MasaGratoR](https://github.com/masagrator)** — протокол SaltyNX и Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — иконки кнопок Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — однофайловый MP3-декодер для User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — открытый патч-даунгрейдер PC v1.0, рекомендуемый в установщике (внешняя ссылка, не включён в сборку)
- **Опциональные ассеты PS2 Visual Effects** (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — возвращают вид версии для PS2. `SEABED.IPL` взят из *PS2 Timecyc & Seabed* (автор — **Kevin**). Знаете, кто опубликовал остальные файлы? Создайте issue, и мы укажем авторов
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — ведущий разработчик, порт на Nintendo Switch и сопровождение
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — соразработчик и бета-тестирование (GInput, эталонная диагностика из `Fura3DXPlus`, ARM64-порт **`CarlNX-Mods`**: ASI Loader / CLEO5 / ModLoader)
- **Бета-тестеры и сообщество** — **Poro**, **Makiii**, **wwwwwe4331**, **Young Fellas**, **Rain (`rainftp`)**, **multifucctional**, **TwinFauza**, **StevensND** (референс оверлея SaltyNX), **Maulana Alif Ramadhan** (индонезийский GXT-мод, протестированный на CarlNX) и сообщество Ganton Project / NS3DX+ / CarlNX
- **Claude** — AI-контрибьютор (портирование, архитектура, поиск первопричин и помощь с кодом)
- **Gemini** — AI-контрибьютор (отладка, анализ телеметрии, планирование релизов и документация)

---

## 📄 Лицензия

- **CarlNX (Project Ganton)** — платформенный слой Nintendo Switch (`port/linux/`), скрипты сборки, BYOA-инструменты установщика (`tools/installer/`) и документация:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Базовый движок (`sa_modern`)**:
  Основан на **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** и вкладе его участников.

Весь оригинальный исходный код и инструменты в этом репозитории являются свободным программным обеспечением под лицензией **GNU General Public License v3.0 или более поздней версии (`GPL-3.0-or-later`)** — полный текст приведён в файле [LICENSE](LICENSE).

Данная лицензия **не распространяется** и не предоставляет никаких прав на:
- **Grand Theft Auto: San Andreas**: все оригинальные исполняемые файлы, данные, звук и ресурсы игры принадлежат Rockstar Games и Take-Two Interactive. Репозиторий не содержит защищённых авторским правом игровых файлов или ROM — **строго BYOA**.
- **Сторонние библиотеки, инструменты и ресурсы**: библиотеки в `thirdparty/` и `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg` и др.), `devkitPro`/`libnx`, `OpenAL Soft`, иконки **Kenney** (`CC0`) и внешние инструменты по ссылкам (например, **Jetpack Downgrader**) распространяются по собственным лицензиям.
