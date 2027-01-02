<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <a href="README_ZH.md">🇨🇳 中文</a> • <b>🇷🇺 Русский</b>
</p>

<p>
  <b>Нативный ARM64-порт Grand Theft Auto: San Andreas (PC v1.0) для Nintendo Switch (<code>libnx</code>)</b><br>
  Бесплатный, с открытым кодом и строго BYOA: файлы игры вы предоставляете сами.<br>
  Основан на декомпиляции <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2">
    <img src="https://img.shields.io/badge/Релиз-v1.0.2%20Stable-brightgreen?style=for-the-badge&logo=github" alt="v1.0.2 Stable">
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
    <img src="https://img.shields.io/badge/Support-Tako%20(Worldwide%20%2F%20PayPal)-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Support on Tako (Worldwide & Indonesia)">
  </a>
  <a href="https://ko-fi.com/gantonproject">
    <img src="https://img.shields.io/badge/Support-Ko--fi-FF6433?style=for-the-badge&logo=kofi&logoColor=white" alt="Support on Ko-fi">
  </a>
</p>

<p>
  <a href="#требования">Требования</a> •
  <a href="#установка">Установка</a> •
  <a href="#возможности">Возможности</a> •
  <a href="#управление">Управление</a> •
  <a href="#settingsini">settings.ini</a> •
  <a href="#решение-проблем--faq">Решение проблем</a> •
  <a href="#как-сообщить-об-ошибке">Сообщить об ошибке</a> •
  <a href="#сборка-из-исходников">Сборка</a> •
  <a href="#сообщество-и-благодарности">Авторы</a>
</p>

</div>

---

CarlNX запускает ПК-версию San Andreas прямо на Switch как homebrew-приложение (`gta_sa.nro`). Это не эмулятор, не стриминг и не порт мобильной версии или Definitive Edition. Код игры собран для ARM64-процессора Switch и использует `libnx`, OpenGL ES (Mesa) и OpenAL Soft.

> [!WARNING]
> **Файлы игры не прилагаются.** В CarlNX нет данных Rockstar Games / Take-Two Interactive, исполняемых файлов, пакетов `.nsp` и ключей. Вам нужна собственная легально приобретённая копия GTA: San Andreas для ПК.
>
> CarlNX бесплатен. Если вы за него заплатили, вас обманули. «NX» — это всего лишь кодовое имя Switch у Nintendo; проект не связан ни с какими другими группами.

---

## Требования

### Консоль
- Nintendo Switch с **Atmosphère**.
- Карта microSD в формате **FAT32**, желательно класса A2, примерно с 5 ГБ свободного места. Избегайте **exFAT**: на консолях с homebrew файлы на ней гораздо чаще повреждаются после вылета или внезапного отключения.
- Запуск через **Title Takeover**, а не из Альбома. См. [Запуск](#запуск).

### Файлы игры
> [!IMPORTANT]
> **Используйте чистые, неизменённые файлы оригинальной ПК-версии 1.0.**

| Ваша копия | Подходит? |
| :--- | :--- |
| Оригинальная ПК-версия **v1.0**, чистая, без модов | ✅ Да |
| Ваша собственная копия для ПК: диск v1.01 / v2.0, Steam или Rockstar Games Launcher | ✅ После отката до v1.0. См. [гайд по дампу](readme-dump_RU.md) |
| «Рип», «репак», «lite»-версия или сборка с установленными модами | ❌ Нет. Звук и другие файлы в них часто удалены, сжаты или изменены |
| Версия для Android, iOS, PS2 или Xbox | ❌ Нет |
| The Trilogy – The Definitive Edition | ❌ Нет |

Полная папка `audio` занимает не менее 2,4 ГБ и содержит все 16 файлов в `audio/streams`.

**Делаете это впервые?** Пошаговый гайд по дампу охватывает DVD, Steam и Rockstar Games Launcher: [🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

---

## Установка

### Первая установка через установщик для ПК (Windows)
Установщик проверяет вашу копию игры, включая звуковые файлы, и копирует её на SD-карту вместе с `gta_sa.nro`.

1. Скачайте `CarlNX_v1.0.0.zip` из [релиза v1.0.0](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.0). Распакуйте его, затем распакуйте лежащий внутри `CarlNX_Installer_v1.0.0_win64.zip`. Папка `_internal` должна оставаться рядом с `CarlNX_Installer.exe`.
2. Запустите `CarlNX_Installer.exe`. Выберите папку с чистой PC v1.0 и целевую папку `sdmc:/switch/CarlNX/`. Файлы на ПК не изменяются; в копию на SD-карте добавляется уведомление CarlNX на экране загрузки (`models/txd/loadscs.txd`).
3. Скачайте `gta_sa.nro` из [релиза v1.0.2](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2) и замените им `sdmc:/switch/CarlNX/gta_sa.nro`. Установщик пока версии `v1.0.0`, и копирует он `gta_sa.nro` той же версии.

**Linux (x86-64):** [`tools/installer/build_linux.sh`](tools/installer/build_linux.sh) собирает тот же установщик в виде `.AppImage` и `.tar.gz` (нужен `podman` или `docker`).

### Первая установка вручную
Скопируйте папки из чистой PC v1.0, чтобы SD-карта выглядела так:

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX со страницы релиза
├── anim/                    # Обязательно
├── audio/                   # Обязательно: CONFIG, SFX и streams
├── data/                    # Обязательно
├── models/                  # Обязательно
├── text/                    # Обязательно
├── movies/                  # Необязательно: Logo.mpg и GTAtitles.mpg
├── carlnx_benchmark.txt     # Создаётся бенчмарком
└── user/                    # Создаётся при первом запуске
    ├── GTASAsf1..8.b        # Сохранения, совместимые с PC v1.0
    ├── settings.ini         # Настройки CarlNX
    ├── carlnx.log           # Диагностический лог, а также carlnx.prev.log … prev4.log
    ├── carlnx_shaders.txt   # Шейдеры, которые будут подготовлены при следующем запуске
    ├── alsoft.ini           # Настройки OpenAL Soft
    ├── Gallery/             # Фотографии с внутриигровой камеры
    └── User Tracks/         # Ваша музыка: .mp3, .ogg и .wav
```

### Обновление
Сделайте резервную копию `sdmc:/switch/CarlNX/user/`, затем замените `gta_sa.nro`. Файлы игры, настройки и сохранения останутся без изменений.

Обновиться можно и по Wi-Fi без ПК, через [**GantonLauncher**](https://github.com/Holymagi/GantonLauncher): он проверяет SHA-256 каждой загрузки.

### Запуск
1. Удерживайте **`R`** при запуске любой установленной игры и не отпускайте, пока не откроется Homebrew Menu. Это и есть **Title Takeover**: CarlNX получает всю память консоли (около 3,2 ГБ).
2. Выберите **CarlNX**.

> [!IMPORTANT]
> **Не запускайте CarlNX из Альбома (Applet Mode).** Там доступно лишь около 400 МБ памяти, поэтому такой режим не поддерживается. В строке `UNIT MODE CHECK` на экране запуска должно быть `TITLE TAKEOVER`.

Чтобы получить иконку в меню HOME, сделайте собственный форвардер по [этой инструкции](docs/nro-to-nsp-forwarder.md). Официальные релизы содержат только `.nro`.

---

## Что нового в v1.0.2

- **Исправлен вылет:** игра больше не закрывается, если открыть мастерскую тюнинга пешком через Debug Menu (`CARMOD1`, `CARMOD2`, `CARMOD3`).
- **Панель FPS, режим `DETAILS`:** новая строка показывает время GPU на кадр, его пик и уровень MSAA, который действительно использует графический драйвер. В этом режиме они пишутся и в `carlnx.log`, так что отчёты о производительности стали подробнее.
- **Эффекты колёс:** дым шин, песок, пыль и водяные брызги на Switch теперь рисуются меньшим числом более плотных частиц, чтобы GPU приходилось рисовать меньше.

---

## Возможности

### Игра
- Игра PC v1.0 со всеми **8 слотами сохранений**, совместимыми с сохранениями PC v1.0.
- Оригинальные вступительные ролики, если вы скопируете папку `movies`.
- Пропорциональные HUD, радар, меню и карта на **широком экране 16:9**.

### CarlNX Signature Sky
- Собственные цвета неба CarlNX для каждого города, времени суток и погоды. Выберите `CARLNX` или `VANILLA PC` в `Options → Display → SKY THEME` (`SkyTheme` в [settings.ini](#settingsini)). Ваш `timecyc.dat` не изменяется.

![Цвета неба с 02:00 до 22:30 при 13 видах погоды, рядом: Vanilla PC, оригинальная PS2 и CarlNX](https://imglink.cc/cdn/JPosqrq2Gd.png)

*Расчётные цвета неба. Слева: Vanilla PC. В центре: оригинальная PS2. Справа: CarlNX, где пересвета цвета (clipping) 0% (Vanilla PC — 38,5%, PS2 — 10,0%).*

### Портативный режим и док
- Работает в обоих режимах; консоль можно ставить в док и вынимать прямо во время игры.
- Игра запускается в 1280×720. В настройках Display можно выбрать 1920×1080.
- **Сенсорный экран** в портативном режиме: меню, карта (перетаскивание, масштаб двумя пальцами, долгое нажатие для метки) и Debug Menu.
- `VSYNC` можно включить или выключить; ограничитель кадров: 25, 30, 60, 90, 120, 140, 300 или без ограничения.

### Контроллеры
- Экран **Controller Setup** с изображениями Joy-Con и Pro Controller и автоматическим определением.
- Две раскладки, **MODERN** и **PS2 CLASSIC**, с отдельным переназначением кнопок пешком и в транспорте.
- **HD Rumble** с направлением влево / вправо и разными ощущениями для оружия, столкновений, взрывов и транспорта. Сила: 50%, 75% или 100%.
- **Прицеливание гироскопом** для свободного прицела и оружия с оптикой (по умолчанию выключено).

### Звук
- **OpenAL Soft**, 48 кГц: эффекты, диалоги и все радиостанции.
- **User Tracks**: положите файлы `.mp3`, `.ogg` или `.wav` в `user/User Tracks/`.
- **Walkman Mode**: радио во время ходьбы.

### Debug Menu (`L3 + R3`)
- Читы, оружие, транспорт, погода, время, скорость игры и клавиатура для чит-кодов ПК-версии.
- 101 сюжетная миссия, интерьеры, 35 точек телепорта и 31 скин сюжетных персонажей.
- **Freecam** для фото и видео: режим штатива, 24 позы CJ, зум, наклон, замедление и чистый экран.
- **Бенчмарк**: 5 фиксированных сцен со средним FPS, 1% low, временем кадра для игры, потока рендера и GPU, рывками с их причиной и указанием, что ограничивает частоту кадров. Отчёт сохраняется в `carlnx_benchmark.txt`.
- **Upscaler / Sharpening** (экспериментально, по умолчанию выключено): AMD CAS, SGSR v1 и FSR 1.0. HUD и меню остаются в полном разрешении.

### Экраны запуска и завершения
- **Проверка при запуске** в стиле аркадного автомата показывает консоль, прошивку, файлы игры и вывод звука. Она продолжится через 10 секунд или по нажатию `A` / `+`. `L3 + R3` открывает проверку звука.
- Если важных файлов не хватает, экран предупреждения назовёт их и подаст звуковой сигнал.
- **Проверка при завершении** около 2 секунд показывает, что сохранено и остановлено; сбои отмечены красным.

### Диагностика
- **`user/carlnx.log`** записывает данные о консоли, настройках, памяти, производительности, рывках и ошибках. Логи четырёх предыдущих сеансов тоже сохраняются.
- При вылете в лог попадают адреса, которые разработчики могут расшифровать с помощью `gta_sa.elf.symbols.txt`.
- Частоты только считываются. CarlNX никогда не меняет настройки `sys-clk`.
- По желанию — FPS и разрешение в Status Monitor через **SaltyNX** 0.7.0 или новее.

### Производительность
Результаты встроенного бенчмарка `v1.0.0-rc2` на двух Switch V2, 1280×720, VSYNC и ограничитель кадров выключены:

| Средний FPS | Портативный, 1020 / 307 / 1331 МГц, SGSR v1 | Док, 1020 / 768 / 1600 МГц, AMD CAS |
| :--- | ---: | ---: |
| Grove Street | 57,9 | 55,9 |
| Vinewood | 42,9 | 41,4 |
| Downtown Los Santos | 47,3 | 52,7 |
| Gant Bridge | 86,6 | 80,2 |
| Las Venturas Strip | 37,8 | 32,7 |

Частоты указаны в порядке CPU / GPU / RAM. В большинстве мест всё упирается в CPU, поэтому снижение разрешения или апскейлер помогают меньше, чем можно ожидать. Для ровной картинки установите ограничитель на 30.

---

## Управление

| Кнопка | Действие |
| :--- | :--- |
| `L3 + R3` | Открыть или закрыть Debug Menu |
| `ZL` / `ZR` пешком | Прицел / огонь |
| `ZL` / `ZR` в транспорте | Тормоз и задний ход / газ |
| `L` / `R` / `L + R` в транспорте | Взгляд влево / вправо / назад |
| `A` в транспорте | Ручной тормоз |

Это раскладка MODERN по умолчанию. Изменить её можно в `Options → Controller Setup → Redefine Controls`.

<details>
<summary><b>Управление Freecam</b></summary>

Запуск: `Debug Menu → FREECAM`.

| Кнопка | Действие |
| :--- | :--- |
| `MINUS` | Переключение между камерой и управлением CJ (штатив) |
| `R3` | В режиме штатива камера следит за CJ |
| `X` | Время: 1.0x, 0.5x, 0.25x, стоп |
| `Y` | Скрыть или показать оверлей |
| `D-pad ←/→` | Предыдущая / следующая поза CJ |
| `D-pad ↑/↓` | Зум |
| `L + D-pad ←/→` | Повернуть CJ |
| `L + D-pad ↑/↓` | Пошаговая прокрутка позы |
| `R + D-pad ←/→` | Наклон камеры |
| `R + D-pad ↑/↓` | Пауза или повтор позы / сброс зума и наклона |

</details>

---

## settings.ini

Файл `sdmc:/switch/CarlNX/user/settings.ini` создаётся при первом запуске. Большинство настроек есть и в меню игры. Редактируйте файл только при закрытой игре.

| Настройка | По умолчанию | Значения |
| :--- | :---: | :--- |
| `SaltyNXOverlay` | `0` | `1` передаёт FPS и разрешение в Status Monitor. Нужен SaltyNX 0.7.0 или новее. В файлах от `v0.8.0` и старше может остаться `1` |
| `Renderer` | `gles2` | OpenGL ES, единственный рендерер в сборке для Switch. Не меняйте |
| `StreamingBudgetMB` | `0` | Память для загрузки мира. `0` — автоматически (до 128 МБ); `50`–`256` — вручную |
| `VSync` | `1` | `0` выключает |
| `SkyTheme` | `1` | Цвета неба: `1` — фирменные CarlNX, `0` — как на PC. Также `Options → Display → SKY THEME`. С `timecyc.dat` из мода всегда используются цвета мода |
| `FrameLimit` | – | Записывается пунктом `Options → Display → Advanced → Frame Limiter`, изначально 30. Меняйте там, а не здесь |
| `FXAA` | `0` | `1` включает сглаживание краёв |
| `Vibration` | `1` | `0` выключает HD Rumble |
| `VibrationStrength` | `75` | `50`, `75` или `100` |
| `ControllerLayout` | `0` | `0` MODERN, `1` PS2 CLASSIC |
| `StickDeadzone` | `14` | `6`–`30` (%) |
| `CameraSensitivity`, `AimSensitivity` | `100` | `50`–`200` (%) |
| `GyroAim` | `0` | `1` включает прицеливание гироскопом |
| `GyroSensitivity` | `100` | `50`–`300` (%) |
| `GyroInvertY` | `0` | `1` инвертирует верх и низ |
| `ShowFPS` | `1` | Панель FPS: `1` — одна строка, `2` добавляет время по частям кадра, время GPU, уровень MSAA, частоты, температуру и память. `0` скрывает её и отключает строки о производительности в `carlnx.log`. Не выключайте, если собираетесь сообщить о проблеме |
| `DbgUpscaler` | `0` | `0` выключает экспериментальный апскейлер, например если он вызывает проблемы |

---

## Решение проблем / FAQ

### Игра вылетает в главном меню, а в логе есть `pread failed on AUDIO\SFX\GENRL`
CarlNX нашёл звуковой файл, но не смог его прочитать. Обычные причины:
- папка `audio` повреждена: копирование прервалось или на SD-карте есть ошибки
- файлы взяты из рипа, репака, сборки с модами или другой версии игры
- `audio/CONFIG` и `audio/SFX` взяты из двух разных копий

**Проверьте размеры** (в Windows: правый клик по файлу → «Свойства» → «Размер», а не «На диске»):

| Файл чистой PC v1.0 | Точный размер |
| :--- | ---: |
| `audio/SFX/GENRL` | 25 170 572 байт (24,0 МБ) |
| `audio/CONFIG/BankLkup.dat` | 8 520 байт (8,32 КБ) |
| `audio/CONFIG/BankSlot.dat` | 216 902 байт (211 КБ) |
| `audio/CONFIG/PakFiles.dat` | 468 байт |

**Как исправить:**
1. Удалите всю папку `sdmc:/switch/CarlNX/audio/`. Сохранения лежат в `user/`, их это не затронет.
2. Заново скопируйте папку `audio` целиком из чистой PC v1.0. Не смешивайте файлы из разных копий.
3. Безопасно извлеките карту и проверьте размеры файлов на ней.
4. Если размеры верны, а ошибка повторяется, дело, скорее всего, в карте. Сделайте резервную копию, проверьте карту на ошибки и отформатируйте её в **FAT32** или попробуйте другую.

### Какую карту microSD выбрать?
Берите оригинальную карту известной марки:
- **Формат:** **FAT32**, не exFAT.
- **Класс:** **A1** или **A2**. Лучше **A2**: с ней игра работает быстрее всего, ведь при перемещении по карте она читает много мелких файлов.
- **Скорость:** **U3 / V30**.

Избегайте безымянных и поддельных карт, а также карт без отметки A1 или A2 (иногда их называют «A0»). Во время чтения они могут давать сбои: ошибки ввода-вывода на звуковых файлах вроде `AUDIO\SFX\GENRL`, рывки или вылет.

### Игра закрывается при запуске или ей не хватает памяти
Вероятно, вы запустили её из Альбома. Используйте [Title Takeover](#запуск).

### Экран запуска показывает `CAUTION : BOOT ERROR`
Не хватает файлов игры; экран называет, каких именно. Скопируйте их из папки с чистой PC v1.0 в `sdmc:/switch/CarlNX/`.

### Нет звука или молчит радио
Проверьте, что в `audio/streams` есть все 16 файлов, а папка `audio` занимает не менее 2,4 ГБ. В рипах часто нет радио и диалогов.

### Можно ли использовать моды?
Сначала убедитесь, что игра работает с чистыми файлами. После этого:
- **Замена файлов** (`gta3.img`, текстуры, данные, тексты `.gxt`) может работать, но на ваш страх и риск. Не сообщайте об ошибках из копии с модами.
- Плагины **CLEO, ModLoader и ASI** для Windows на Switch не работают. Отдельный экспериментальный проект [CarlNX-Mods](https://github.com/Holymagi/CarlNX-Mods), созданный вместе с FuraHan, предлагает их ARM64-версии. Пакет модов подходит только к тому релизу CarlNX, для которого он собран.

### Известные проблемы
- При первом посещении района возможны короткие рывки, пока готовятся новые шейдеры и текстуры.
- В режиме штатива Freecam нельзя использовать снайперскую винтовку, РПГ и фотокамеру, а если CJ уходит далеко, дальние детали пропадают.
- Если взорвать авиалайнер из Debug Menu во время сцены перелёта, HUD и кнопка `+` могут заблокироваться, пока их не сбросит другое действие.
- SGSR v1 и FSR 1.0 не проверялись в доке.

---

## Как сообщить об ошибке

Сначала поищите среди [существующих issues](https://github.com/Holymagi/CarlNX/issues), затем создайте новый и укажите:

1. **`sdmc:/switch/CarlNX/user/carlnx.log`, прикреплённый файлом. Это обязательно.** Новый лог создаётся при каждом запуске, поэтому скопируйте его, прежде чем снова открывать игру. Если уже открыли, приложите `carlnx.prev.log`.
2. Версию CarlNX, модель Switch, прошивку и версию Atmosphère, режим (портативный или док) и разгон, если он есть.
3. Что вы делали, чего ожидали и что произошло. Фото или короткое видео помогут.
4. При проблемах с производительностью — `carlnx_benchmark.txt`. При вылетах — также отчёт из `sdmc:/atmosphere/crash_reports/`.

> [!CAUTION]
> **Никогда не называйте сайты для скачивания игры, репаки и файлы игры, не давайте на них ссылок и не делитесь ими** в issues, комментариях и pull request. Такие сообщения удаляются. Поддержка оказывается только для чистых копий PC v1.0.

---

## Сборка из исходников

Установите devkitPro с пакетами `switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo` и `switch-zlib`. Затем в оболочке devkitPro:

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
  -DCARLNX_BETA_BUILD=OFF \
  -DGTASA_NRO_VERSION=1.0.2

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Результат: `build/switch/gta_sa.nro`.

| Папка | Содержимое |
| :--- | :--- |
| `src/Game/` | Код игры на C++98; изменения для Switch — за `#ifdef __SWITCH__` |
| `port/linux/platform/` | Платформенный слой. Вызовы `libnx` вынесены в файлы на C11, такие как `switch_boot.c` и `switch_diag.c` |
| `port/linux/renderer/` | Рендерер OpenGL ES |
| `tools/installer/` | Установщик для ПК на Python |

Перед созданием pull request прочитайте [`CONTRIBUTING.md`](CONTRIBUTING.md).

---

## Контрольные суммы

Размер и SHA-256 файлов `gta_sa.nro` и `gta_sa.elf.symbols.txt` указаны на [странице релиза v1.0.2](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2). Файл символов нужен только для отчётов о вылетах и модов.

| Файл | Размер | SHA-256 |
| :--- | ---: | :--- |
| `gta_sa.nro` (v1.0.2) | 13 642 865 байт | `a688888163c9f420302d77a0652b13ad3634b4d6b7a7d4f14f0faf58b3de1b8f` |
| `gta_sa.elf.symbols.txt` (v1.0.2) | 2 947 423 байт | `cb4fd854cab92e7e49693ecacb33d4d832b4c8300cf5c4c65409d3e1f0df8b7b` |

<details>
<summary><b>Контрольные суммы установщика (v1.0.0) и примечание об антивирусах</b></summary>

Установщик для Windows имеет открытый код, собран с помощью PyInstaller и не подписан цифровой подписью, поэтому некоторые антивирусы могут ошибочно на него реагировать. Исходный код можно прочитать или запустить самостоятельно: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py).

| Файл | Размер | SHA-256 |
| :--- | ---: | :--- |
| `CarlNX_v1.0.0.zip` | 22.20 MiB | `b55092d678a6180a63f831ca4bd3c1672d0dbb5182d631ed68cd2845a16fae44` |
| `CarlNX_Installer_v1.0.0_win64.zip` | 15.54 MiB | `953a5047e6689ee1b0221711564a207830f2db1d31c51144261fe92d84cef085` |
| `CarlNX_Installer.exe` | 3.37 MiB | `d128a752bf5962b013615e90359b7f971b342d9011cdeb5db43721165f3cd235` |

</details>

---

## Планы

- **`v1.0.3`**: поддержка китайского, японского и корейского текста
- **`v1.2.0`**: стиль меню PlayStation 2 (по желанию)
- **Исследования**: рендерер `deko3d`, User Tracks в Opus и новые инструменты CarlNX-Mods

Изменения в прошлых версиях — на [странице релизов](https://github.com/Holymagi/CarlNX/releases).

---

## Сообщество и благодарности

- **Discord** (Ganton Project / NS3DX+ / CarlNX): [discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp**: [группа](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H) • [канал](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Пожертвования** (необязательно): [Tako](https://tako.id/hananookleafproject/gift) — работает по всему миру, не только в Индонезии (поддерживаются международные платежи через PayPal и Visa/Mastercard через PayPal, а также локальные кошельки и QRIS). CarlNX всегда будет бесплатным.
- **Ko-fi** (пожертвования, необязательно): [ko-fi.com/gantonproject](https://ko-fi.com/gantonproject)

### Команда
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — ведущая разработка, порт на Switch и поддержка
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — совместная разработка и тестирование (GInput, образец диагностического логирования из `Fura3DXPlus`, CarlNX-Mods)
- **Тестировщики и сообщество** — Poro, Makiii, wwwwwe4331, Young Fellas, Rain (`rainftp`), multifucctional, TwinFauza, StevensND (образец homebrew-оверлея для SaltyNX), Maulana Alif Ramadhan (индонезийский GXT-мод, проверенный на CarlNX) и всё сообщество Ganton Project / NS3DX+ / CarlNX
- **Claude** и **Gemini** — ИИ-участники (код, отладка, анализ логов и документация)

### Используется в проекте
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — декомпиляция GTA: San Andreas PC v1.0
- **devkitPro / libnx** — инструментарий homebrew для Switch
- **OpenAL Soft** — звук
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg)** (Dominic Szablewski) — вступительные ролики
- **dr_mp3** (mackron) — User Tracks в MP3
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS и FSR 1.0** (MIT), **[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr)** (Qualcomm, BSD-3-Clause) — шейдеры апскейлеров ([лицензии](docs/third-party.md))
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX и Status Monitor
- **[Kenney](https://kenney.nl/assets/input-prompts)** — иконки кнопок Switch (CC0)
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — откат до PC v1.0 (только ссылка, в комплект не входит)

---

## Лицензия

Платформенный слой CarlNX (`port/linux/`), скрипты сборки, установщик и документация: **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**. Движок основан на [Almamu/sa_modern](https://github.com/Almamu/sa_modern) и работе его участников.

Весь оригинальный исходный код и инструменты здесь — свободное ПО под **GNU General Public License версии 3.0 или новее** (`GPL-3.0-or-later`). См. [LICENSE](LICENSE).

Лицензия **не** распространяется на:
- **Grand Theft Auto: San Andreas.** Игра, её исполняемые файлы, данные и звук принадлежат Rockstar Games и Take-Two Interactive. Ничего из этого в репозитории нет.
- **Сторонние библиотеки, инструменты и ресурсы**: у них собственные лицензии.
