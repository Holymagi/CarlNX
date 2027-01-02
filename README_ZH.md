<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <b>🇨🇳 中文</b> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>《侠盗猎车手：圣安地列斯》（PC v1.0）的 Nintendo Switch 原生 ARM64（<code>libnx</code>）移植版</b><br>
  免费、开源，严格遵循 BYOA：游戏文件由您自备。<br>
  基于 <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> 反编译项目。
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2">
    <img src="https://img.shields.io/badge/版本-v1.0.2%20Stable-brightgreen?style=for-the-badge&logo=github" alt="v1.0.2 Stable">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/OTA%20更新器-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
  </a>
  <a href="readme-dump_ZH.md">
    <img src="https://img.shields.io/badge/%E6%8C%87%E5%8D%97-%E6%8F%90%E5%8F%96%20GTA%20SA%20PC%20v1.0-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white" alt="提取 GTA SA PC v1.0 指南">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/许可证-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/平台-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/原则-100%25%20免费%20%7C%20BYOA-blue?style=for-the-badge" alt="免费与 BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-加入社区-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Support-Tako%20(Worldwide%20%2F%20PayPal)-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Support on Tako (Worldwide & Indonesia)">
  </a>
  <a href="https://ko-fi.com/gantonproject">
    <img src="https://img.shields.io/badge/Support-Ko--fi-FF6433?style=for-the-badge&logo=kofi&logoColor=white" alt="Support on Ko-fi">
  </a>
</p>

<p>
  <a href="#使用要求">使用要求</a> •
  <a href="#安装">安装</a> •
  <a href="#功能">功能</a> •
  <a href="#操作">操作</a> •
  <a href="#settingsini">settings.ini</a> •
  <a href="#故障排除与常见问题">故障排除</a> •
  <a href="#反馈问题">反馈问题</a> •
  <a href="#从源码编译">编译</a> •
  <a href="#社区与致谢">致谢</a>
</p>

</div>

---

CarlNX 以自制软件（`gta_sa.nro`）的形式，直接在 Switch 上运行 PC 版《圣安地列斯》。它不是模拟器，不是串流客户端，也不是手机版或终极版的移植。游戏代码针对 Switch 的 ARM64 处理器编译，使用 `libnx`、OpenGL ES（Mesa）和 OpenAL Soft。

> [!WARNING]
> **不包含任何游戏文件。** CarlNX 不含 Rockstar Games / Take-Two Interactive 的数据、可执行文件、`.nsp` 安装包或密钥。您需要自备合法获得的 PC 版 GTA: San Andreas。
>
> CarlNX 完全免费。如果您为它付了钱，那您就是被骗了。“NX”只是任天堂对 Switch 的开发代号，本项目与任何其他组织无关。

---

## 使用要求

### 主机
- 运行 **Atmosphère（大气层）** 的 Nintendo Switch。
- **FAT32** 格式的 microSD 卡，建议 A2 级，约需 5 GB 可用空间。请避免使用 **exFAT**：在运行自制软件的主机上，程序崩溃或突然断电后，exFAT 上的文件更容易损坏。
- 通过 **Title Takeover** 启动，不要从相册启动。见[启动游戏](#启动游戏)。

### 游戏文件
> [!IMPORTANT]
> **请使用原版 PC 1.0 的纯净文件，不要做任何修改。**

| 您的版本 | 能用吗？ |
| :--- | :--- |
| 原版 PC **v1.0**，纯净、无 Mod | ✅ 可以 |
| 您自己的 PC v1.01 / v2.0 光盘版、Steam 版或 Rockstar Games Launcher 版 | ✅ 降级到 v1.0 后可以。见[提取指南](readme-dump_ZH.md) |
| “精简版”、“重新打包版”（repack）或已内置 Mod 的整合包 | ❌ 不行。音频等文件常常缺失、被压缩或被改动 |
| Android、iOS、PS2 或 Xbox 版 | ❌ 不行 |
| 三部曲终极版（The Definitive Edition） | ❌ 不行 |

完整的 `audio` 文件夹至少有 2.4 GB，且 `audio/streams` 中有全部 16 个文件。

**第一次操作？** 分步提取指南涵盖 DVD、Steam 和 Rockstar Games Launcher 版本：[🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

---

## 安装

### 首次安装：使用 PC 安装器（Windows）
安装器会检查您的 PC 版游戏文件（包括音频文件），并将其与 `gta_sa.nro` 一起复制到 SD 卡。

1. 从 [v1.0.0 发布页](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.0)下载 `CarlNX_v1.0.0.zip`。解压后，再解压其中的 `CarlNX_Installer_v1.0.0_win64.zip`。`_internal` 文件夹必须与 `CarlNX_Installer.exe` 放在一起。
2. 运行 `CarlNX_Installer.exe`，选择纯净的 PC v1.0 文件夹和目标文件夹 `sdmc:/switch/CarlNX/`。电脑上的文件不会被改动；SD 卡上的副本会在加载画面（`models/txd/loadscs.txd`）中加入 CarlNX 提示。
3. 从 [v1.0.2 发布页](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2)下载 `gta_sa.nro`，替换 `sdmc:/switch/CarlNX/gta_sa.nro`。安装器仍为 `v1.0.0` 版，它复制的 `gta_sa.nro` 也是该版本。

**Linux（x86-64）：** [`tools/installer/build_linux.sh`](tools/installer/build_linux.sh) 可将同一安装器构建为 `.AppImage` 和 `.tar.gz`（需要 `podman` 或 `docker`）。

### 首次安装：手动复制
从纯净的 PC v1.0 游戏中复制文件夹，使 SD 卡内容如下：

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX，来自发布页
├── anim/                    # 必需
├── audio/                   # 必需：CONFIG、SFX 和 streams
├── data/                    # 必需
├── models/                  # 必需
├── text/                    # 必需
├── movies/                  # 可选：Logo.mpg 和 GTAtitles.mpg
├── carlnx_benchmark.txt     # 由基准测试生成
└── user/                    # 首次启动时创建
    ├── GTASAsf1..8.b        # 存档，与 PC v1.0 兼容
    ├── settings.ini         # CarlNX 设置
    ├── carlnx.log           # 诊断日志，另有 carlnx.prev.log 至 prev4.log
    ├── carlnx_shaders.txt   # 下次启动时要预先准备的着色器
    ├── alsoft.ini           # OpenAL Soft 设置
    ├── Gallery/             # 游戏内相机拍摄的照片
    └── User Tracks/         # 您自己的 .mp3、.ogg 和 .wav 音乐
```

### 更新
先备份 `sdmc:/switch/CarlNX/user/`，再替换 `gta_sa.nro`。游戏文件、设置和存档都不会改变。

也可以用 [**GantonLauncher**](https://github.com/Holymagi/GantonLauncher) 通过 Wi-Fi 更新，无需电脑。它会校验每次下载的 SHA-256。

### 启动游戏
1. 启动任意已安装的游戏时按住 **`R`**，直到 Homebrew Menu 打开再松手。这就是 **Title Takeover**，它让 CarlNX 能使用主机的全部内存（约 3.2 GB）。
2. 选择 **CarlNX**。

> [!IMPORTANT]
> **不要从相册（Applet Mode）启动 CarlNX。** 该模式只有约 400 MB 内存，因此不受支持。启动画面的 `UNIT MODE CHECK` 一行应显示 `TITLE TAKEOVER`。

如需 HOME 菜单图标，请按[此指南](docs/nro-to-nsp-forwarder.md)自行制作转发器。官方发布只包含 `.nro`。

---

## v1.0.2 更新内容

- **修复崩溃**：步行时通过 Debug Menu 打开汽车改装店（`CARMOD1`、`CARMOD2`、`CARMOD3`）不再导致游戏关闭。
- **FPS 栏的 `DETAILS` 模式**：新增一行，显示 GPU 每帧耗时、峰值，以及图形驱动实际使用的 MSAA 级别。在此模式下，这些数据也会写入 `carlnx.log`，让性能反馈更清楚。
- **车轮特效**：在 Switch 上，轮胎烟雾、沙子、灰尘和水花改用数量更少、但更浓的粒子绘制，以减少 GPU 的绘制量。

---

## 功能

### 游戏
- 完整的 PC v1.0 游戏，**8 个存档位**，与 PC v1.0 存档兼容。
- 复制 `movies` 文件夹后，可播放原版片头视频。
- **16:9 宽屏**下，HUD、雷达、菜单和地图保持正确比例。

### CarlNX Signature Sky
- CarlNX 专属天空配色，按城市、时间和天气分别设定。可在 `Options → Display → SKY THEME` 中选择 `CARLNX` 或 `VANILLA PC`（[settings.ini](#settingsini) 中的 `SkyTheme`）。您的 `timecyc.dat` 不会被改动。

![02:00 至 22:30、13 种天气下的天空颜色对比：PC 原版、PS2 原版与 CarlNX](https://imglink.cc/cdn/JPosqrq2Gd.png)

*按公式计算的天空颜色。左：PC 原版；中：PS2 原版；右：CarlNX，颜色溢出（clipping）为 0%（PC 原版 38.5%，PS2 10.0%）。*

### 掌机与底座模式
- 两种模式都能运行，游戏过程中可以随时插入或拔出底座。
- 游戏默认以 1280×720 启动，可在 Display 设置中选择 1920×1080。
- 掌机模式支持**触摸屏**：菜单、地图（拖动、双指缩放、长按设置标记点）和 Debug Menu。
- `VSYNC` 可开可关；帧率限制可选 25、30、60、90、120、140、300 或不限制。

### 手柄
- **Controller Setup** 界面显示 Joy-Con 和 Pro 手柄图示，并能自动识别。
- 两种布局：**MODERN** 和 **PS2 CLASSIC**，步行和驾驶可分别改键。
- **HD 震动**：区分左右方向，武器、碰撞、爆炸和载具各有不同手感。强度可选 50%、75% 或 100%。
- **陀螺仪瞄准**：用于自由瞄准和带瞄准镜的武器（默认关闭）。

### 音频
- **OpenAL Soft**，48 kHz：音效、对白和所有电台。
- **User Tracks**：将 `.mp3`、`.ogg` 或 `.wav` 文件放入 `user/User Tracks/`。
- **Walkman Mode（随身听）**：步行时也能听电台。

### Debug Menu（`L3 + R3`）
- 作弊、武器、载具、天气、时间、游戏速度，以及用于输入 PC 作弊码的键盘。
- 101 个剧情任务、室内场景、35 个传送点和 31 个剧情角色皮肤。
- **Freecam（自由镜头）**，用于拍照和录像：三脚架模式、24 种 CJ 姿势、缩放、镜头倾斜、慢动作和无界面画面。
- **基准测试**：5 个固定场景，给出平均 FPS、1% low、游戏 / 渲染线程 / GPU 的每帧耗时、卡顿及其原因，以及限制帧率的因素。报告保存到 `carlnx_benchmark.txt`。
- **Upscaler / Sharpening（超分 / 锐化）**（实验性，默认关闭）：AMD CAS、SGSR v1 和 FSR 1.0。HUD 和菜单始终保持完整分辨率。

### 启动与关闭画面
- 街机风格的**启动检查**会显示主机、固件、游戏文件和声音输出。10 秒后自动继续，也可按 `A` / `+`。按 `L3 + R3` 可打开声音测试。
- 如果缺少重要文件，警告画面会列出文件名并发出提示音。
- **关闭检查**会用约 2 秒显示已保存和已停止的项目，失败的项目以红色标出。

### 诊断
- **`user/carlnx.log`** 记录主机、设置、内存、性能、卡顿和错误，并保留之前四次运行的日志。
- 崩溃时，日志会写入地址，开发者可用 `gta_sa.elf.symbols.txt` 查出对应位置。
- 只读取频率。CarlNX 绝不会更改您的 `sys-clk` 设置。
- 可选：通过 **SaltyNX** 0.7.0 或更高版本，在 Status Monitor 中实时显示 FPS 和分辨率。

### 性能
`v1.0.0-rc2` 内置基准测试在两台 Switch V2 上的结果，分辨率 1280×720，关闭 VSYNC 和帧率限制：

| 平均 FPS | 掌机，1020 / 307 / 1331 MHz，SGSR v1 | 底座，1020 / 768 / 1600 MHz，AMD CAS |
| :--- | ---: | ---: |
| Grove Street | 57.9 | 55.9 |
| Vinewood | 42.9 | 41.4 |
| Downtown Los Santos | 47.3 | 52.7 |
| Gant Bridge | 86.6 | 80.2 |
| Las Venturas Strip | 37.8 | 32.7 |

频率依次为 CPU / GPU / 内存。大多数地方的瓶颈在 CPU，因此降低分辨率或使用超分的帮助可能不如预期。想要帧率平稳，请将帧率限制设为 30。

---

## 操作

| 按键 | 功能 |
| :--- | :--- |
| `L3 + R3` | 打开或关闭 Debug Menu |
| 步行时 `ZL` / `ZR` | 瞄准 / 开火 |
| 驾驶时 `ZL` / `ZR` | 刹车和倒车 / 加速 |
| 驾驶时 `L` / `R` / `L + R` | 向左看 / 向右看 / 向后看 |
| 驾驶时 `A` | 手刹 |

以上是 MODERN 布局的默认按键，可在 `Options → Controller Setup → Redefine Controls` 中更改。

<details>
<summary><b>Freecam 操作</b></summary>

从 `Debug Menu → FREECAM` 启动。

| 按键 | 功能 |
| :--- | :--- |
| `MINUS` | 在移动镜头和操控 CJ（三脚架）之间切换 |
| `R3` | 三脚架模式下，镜头持续对准 CJ |
| `X` | 时间：1.0x、0.5x、0.25x、静止 |
| `Y` | 隐藏或显示界面 |
| `D-pad ←/→` | 上一个 / 下一个 CJ 姿势 |
| `D-pad ↑/↓` | 缩放 |
| `L + D-pad ←/→` | 旋转 CJ |
| `L + D-pad ↑/↓` | 逐步调整姿势动作 |
| `R + D-pad ←/→` | 倾斜镜头 |
| `R + D-pad ↑/↓` | 暂停或循环姿势 / 重置缩放和倾斜 |

</details>

---

## settings.ini

`sdmc:/switch/CarlNX/user/settings.ini` 在首次启动时创建。其中大多数设置也可在游戏菜单中更改。请仅在游戏关闭时编辑此文件。

| 设置 | 默认值 | 可用值 |
| :--- | :---: | :--- |
| `SaltyNXOverlay` | `0` | `1` 将 FPS 和分辨率发送到 Status Monitor，需要 SaltyNX 0.7.0 或更高版本。来自 `v0.8.0` 或更早版本的文件可能仍为 `1` |
| `Renderer` | `gles2` | OpenGL ES，Switch 版唯一的渲染器，请保持不变 |
| `StreamingBudgetMB` | `0` | 用于加载游戏世界的内存。`0` 为自动（最多 128 MB）；`50`–`256` 为手动设置 |
| `VSync` | `1` | `0` 为关闭 |
| `SkyTheme` | `1` | 天空配色：`1` 为 CarlNX 专属，`0` 为 PC 原版。也可在 `Options → Display → SKY THEME` 中更改。使用模组的 `timecyc.dat` 时始终采用模组的颜色 |
| `FrameLimit` | – | 由 `Options → Display → Advanced → Frame Limiter` 写入，初始为 30。请在菜单中更改，不要在此处修改 |
| `FXAA` | `0` | `1` 开启边缘平滑 |
| `Vibration` | `1` | `0` 关闭 HD 震动 |
| `VibrationStrength` | `75` | `50`、`75` 或 `100` |
| `ControllerLayout` | `0` | `0` 为 MODERN，`1` 为 PS2 CLASSIC |
| `StickDeadzone` | `14` | `6`–`30`（%） |
| `CameraSensitivity`、`AimSensitivity` | `100` | `50`–`200`（%） |
| `GyroAim` | `0` | `1` 开启陀螺仪瞄准 |
| `GyroSensitivity` | `100` | `50`–`300`（%） |
| `GyroInvertY` | `0` | `1` 上下反转 |
| `ShowFPS` | `1` | FPS 栏：`1` 为一行，`2` 另外显示帧耗时明细、GPU 耗时、MSAA 级别、频率、温度和内存。`0` 隐藏它，并停止在 `carlnx.log` 中记录性能。反馈问题时请保持开启 |
| `DbgUpscaler` | `0` | `0` 关闭实验性超分，例如在它引发问题时 |

---

## 故障排除与常见问题

### 游戏在主菜单崩溃，日志中有 `pread failed on AUDIO\SFX\GENRL`
CarlNX 找到了声音文件，但无法读取。常见原因：
- `audio` 文件夹已损坏：复制中断，或 SD 卡有错误
- 文件来自精简版、重新打包版、Mod 版或其他版本的游戏
- `audio/CONFIG` 和 `audio/SFX` 来自两份不同的游戏

**核对以下大小**（在 Windows 中：右键单击文件 → 属性 → “大小”，而不是“占用空间”）：

| 纯净 PC v1.0 文件 | 准确大小 |
| :--- | ---: |
| `audio/SFX/GENRL` | 25,170,572 字节（24.0 MB） |
| `audio/CONFIG/BankLkup.dat` | 8,520 字节（8.32 KB） |
| `audio/CONFIG/BankSlot.dat` | 216,902 字节（211 KB） |
| `audio/CONFIG/PakFiles.dat` | 468 字节 |

**解决方法：**
1. 删除整个 `sdmc:/switch/CarlNX/audio/` 文件夹。存档在 `user/` 中，不受影响。
2. 从纯净的 PC v1.0 重新复制完整的 `audio` 文件夹。不要混用不同来源的文件。
3. 安全弹出存储卡，然后核对卡上文件的大小。
4. 如果大小正确但错误仍然出现，很可能是存储卡的问题。请备份数据、检查卡是否有错误，然后格式化为 **FAT32**，或换一张卡再试。

### 应该使用哪种 microSD 卡？
请使用正规品牌的正品卡：
- **格式：** **FAT32**，不要用 exFAT。
- **等级：** **A1** 或 **A2**。建议优先选择 **A2**，以获得最佳运行性能：您在游戏中移动时，游戏会读取大量小文件。
- **速度等级：** **U3 / V30**。

请避免使用杂牌卡、假卡，以及没有 A1 或 A2 标志的卡（有时称为“A0”）。这类卡可能在游戏读取数据时出错，表现为 `AUDIO\SFX\GENRL` 等音频文件的 I/O 错误、卡顿或崩溃。

### 游戏一启动就关闭，或内存不足
您可能是从相册启动的。请使用 [Title Takeover](#启动游戏)。

### 启动画面显示 `CAUTION : BOOT ERROR`
缺少游戏文件，画面上会列出文件名。请从纯净的 PC v1.0 文件夹将它们复制到 `sdmc:/switch/CarlNX/`。

### 没有声音，或电台无声
请确认 `audio/streams` 中有全部 16 个文件，且 `audio` 文件夹至少有 2.4 GB。精简版常常缺少电台和对白。

### 可以使用 Mod 吗？
请先用纯净文件确认游戏能正常运行。之后：
- **替换文件类 Mod**（`gta3.img`、贴图、数据、`.gxt` 文本）可能可用，风险自负。请不要反馈使用 Mod 时出现的问题。
- Windows 版的 **CLEO、ModLoader 和 ASI** 插件无法在 Switch 上运行。独立的实验性项目 [CarlNX-Mods](https://github.com/Holymagi/CarlNX-Mods)（与 FuraHan 合作）提供它们的 ARM64 版本。每个 Mod 包只适用于其对应的那个 CarlNX 版本。

### 已知问题
- 首次进入某个区域时，可能会因准备新的着色器和贴图而短暂卡顿。
- 在 Freecam 的三脚架模式下，无法使用狙击枪、火箭筒和相机；CJ 走远后，远处细节会减少。
- 在飞行过场动画中用 Debug Menu 炸毁客机，可能会锁住 HUD 和 `+` 键，直到其他活动将其重置。
- SGSR v1 和 FSR 1.0 尚未在底座模式下测试。

---

## 反馈问题

请先搜索[已有的 issue](https://github.com/Holymagi/CarlNX/issues)，没有的话再新建，并提供：

1. **以附件形式上传 `sdmc:/switch/CarlNX/user/carlnx.log`，这是必需的。** 每次启动都会生成新日志，因此请在再次打开游戏前先复制它。如果已经打开过，请附上 `carlnx.prev.log`。
2. CarlNX 版本、Switch 机型、固件和 Atmosphère 版本，掌机还是底座模式，以及是否超频。
3. 您做了什么、预期结果和实际结果。照片或短视频会很有帮助。
4. 性能问题请附上 `carlnx_benchmark.txt`；崩溃问题请同时附上 `sdmc:/atmosphere/crash_reports/` 中的报告。

> [!CAUTION]
> **切勿在 issue、评论或 pull request 中提及、链接或分享游戏下载网站、重新打包版或游戏文件。** 此类内容会被删除。我们只为纯净的 PC v1.0 提供支持。

---

## 从源码编译

安装 devkitPro 以及 `switch-dev`、`switch-sdl2`、`switch-mesa`、`switch-openal`、`switch-libvorbis`、`switch-libpng`、`switch-libjpeg-turbo` 和 `switch-zlib`。然后在 devkitPro 终端中运行：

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

生成的文件为 `build/switch/gta_sa.nro`。

| 文件夹 | 内容 |
| :--- | :--- |
| `src/Game/` | 游戏代码（C++98），Switch 相关改动位于 `#ifdef __SWITCH__` 内 |
| `port/linux/platform/` | 平台层。`libnx` 调用集中在 `switch_boot.c`、`switch_diag.c` 等 C11 文件中 |
| `port/linux/renderer/` | OpenGL ES 渲染器 |
| `tools/installer/` | PC 安装器（Python） |

提交 pull request 前，请先阅读 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

---

## 校验和

`gta_sa.nro` 和 `gta_sa.elf.symbols.txt` 的大小与 SHA-256 见 [v1.0.2 发布页](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2)。符号文件只在分析崩溃报告和使用 Mod 时需要。

| 文件 | 大小 | SHA-256 |
| :--- | ---: | :--- |
| `gta_sa.nro` (v1.0.2) | 13,642,865 字节 | `a688888163c9f420302d77a0652b13ad3634b4d6b7a7d4f14f0faf58b3de1b8f` |
| `gta_sa.elf.symbols.txt` (v1.0.2) | 2,947,423 字节 | `cb4fd854cab92e7e49693ecacb33d4d832b4c8300cf5c4c65409d3e1f0df8b7b` |

<details>
<summary><b>PC 安装器（v1.0.0）校验和与杀毒软件说明</b></summary>

Windows 安装器是开源的，使用 PyInstaller 打包，没有数字签名，因此部分杀毒软件可能会误报。您可以自行查看或运行源代码：[`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py)。

| 文件 | 大小 | SHA-256 |
| :--- | ---: | :--- |
| `CarlNX_v1.0.0.zip` | 22.20 MiB | `b55092d678a6180a63f831ca4bd3c1672d0dbb5182d631ed68cd2845a16fae44` |
| `CarlNX_Installer_v1.0.0_win64.zip` | 15.54 MiB | `953a5047e6689ee1b0221711564a207830f2db1d31c51144261fe92d84cef085` |
| `CarlNX_Installer.exe` | 3.37 MiB | `d128a752bf5962b013615e90359b7f971b342d9011cdeb5db43721165f3cd235` |

</details>

---

## 路线图

- **`v1.0.3`**：支持中文、日文和韩文文本
- **`v1.2.0`**：可选的 PlayStation 2 菜单风格
- **研究中**：`deko3d` 渲染器、Opus 格式的 User Tracks，以及更多 CarlNX-Mods 工具

以往版本的更新内容见[发布页](https://github.com/Holymagi/CarlNX/releases)。

---

## 社区与致谢

- **Discord**（Ganton Project / NS3DX+ / CarlNX）：[discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp**：[群组](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H) • [频道](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **捐赠支持**（可选）：[Tako](https://tako.id/hananookleafproject/gift) — 支持全球用户，不限于印度尼西亚（支持国际 PayPal 以及通过 PayPal 使用 Visa/Mastercard，也支持印尼及地区电子钱包与 QRIS）。CarlNX 将永久免费。
- **Ko-fi**（捐赠，可选）：[ko-fi.com/gantonproject](https://ko-fi.com/gantonproject)

### 团队
- **Kishishako Magi / Holymagi（MoeDev / Project Ganton）** — 主开发者，负责 Switch 移植与维护
- **[FuraHan](https://github.com/FuraHan)（NS3DX+）** — 联合开发与测试（GInput、来自 `Fura3DXPlus` 的诊断日志参考、CarlNX-Mods）
- **测试者与社区** — Poro、Makiii、wwwwwe4331、Young Fellas、Rain（`rainftp`）、multifucctional、TwinFauza、StevensND（SaltyNX 自制软件叠加层参考）、Maulana Alif Ramadhan（已在 CarlNX 上测试的印尼语 GXT Mod），以及 Ganton Project / NS3DX+ / CarlNX 社区的每一位成员
- **Claude** 和 **Gemini** — AI 贡献者（代码、调试、日志分析和文档）

### 使用的项目
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — GTA: San Andreas PC v1.0 反编译项目
- **devkitPro / libnx** — Switch 自制软件工具链
- **OpenAL Soft** — 音频
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg)**（Dominic Szablewski）— 片头视频
- **dr_mp3**（mackron）— MP3 格式的 User Tracks
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS 与 FSR 1.0**（MIT）、**[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr)**（Qualcomm，BSD-3-Clause）— 超分着色器（[许可证](docs/third-party.md)）
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX 与 Status Monitor
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Switch 按键图标（CC0）
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — PC v1.0 降级工具（仅提供链接，未内置）

---

## 许可证

CarlNX 平台层（`port/linux/`）、构建脚本、安装器和文档：**Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**。引擎基于 [Almamu/sa_modern](https://github.com/Almamu/sa_modern) 及其贡献者的成果。

此处所有原创源代码和工具均为自由软件，采用 **GNU 通用公共许可证 v3.0 或更高版本**（`GPL-3.0-or-later`）。见 [LICENSE](LICENSE)。

本许可证**不**涵盖：
- **Grand Theft Auto: San Andreas。** 游戏及其可执行文件、数据和音频归 Rockstar Games 与 Take-Two Interactive 所有，本仓库不包含其中任何内容。
- **第三方库、工具和素材**，它们沿用各自的许可证。
