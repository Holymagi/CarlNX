<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <b>🇨🇳 中文</b> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>开源原生 Nintendo Switch (HorizonOS / ARM64) 平台移植版《侠盗猎车手：圣安地列斯》(PC v1.0)</b><br>
  使用 C++98 / C11 (<code>libnx</code>)、<code>OpenGL ES 3.2 (Mesa)</code> 与 <code>OpenAL Soft</code> 构建 — 基于 <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> 反编译项目。
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">
    <img src="https://img.shields.io/badge/版本-v0.9.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.9.1 BETA">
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
    <img src="https://img.shields.io/badge/赞助支持-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Tako 赞助">
  </a>
</p>

<p>
  <a href="readme-dump_ZH.md">提取指南</a> •
  <a href="#-下载与安装">下载与安装</a> •
  <a href="#-当前状态v091-beta">当前状态</a> •
  <a href="#%EF%B8%8F-架构与源码编译">源码编译</a> •
  <a href="#-mod-支持常见问题">Mod FAQ</a> •
  <a href="#%EF%B8%8F-杀软说明与-sha-256-校验">SHA-256</a> •
  <a href="#%EF%B8%8F-开发路线图">路线图</a> •
  <a href="#-社区支持与致谢">致谢</a> •
  <a href="#-许可证">许可证</a>
</p>

</div>

---

> [!WARNING]
> **免责声明、BYOA 与反盗版政策**
> - **100% 免费、非商业且开源 (`GPL-3.0-or-later`)：** 请勿付费购买 CarlNX，也禁止通过付费墙或广告短链二次分发。
> - **严格 BYOA（自备游戏资产）：** 本仓库及 `v0.9.1 BETA` 发布文件中**不包含**任何 Rockstar Games / Take-Two Interactive 版权游戏数据、游戏可执行文件、`.nsp` 安装包或 `prod.keys`。您必须自行提供合法获取的 **GTA: San Andreas PC v1.0** 文件。
> - **支持范围：** 仅针对经验证的纯净 PC v1.0 安装提供排查支持。盗版或重度魔改版本需自行承担风险（**DWYOR**）。
> - *“NX”* 仅指 **Nintendo Switch**（任天堂主机开发代号），与其他组织无关。

> [!IMPORTANT]
> **必须使用 Title Takeover 模式：** 启动已安装的 Switch 游戏时请按住 **`R`** 键进入 Homebrew Menu 以获取 **完整内存权限（Full RAM）**。**不支持相册（Applet Mode）模式。**

---

## ✨ 版本亮点 (`v0.9.1 BETA`)

### `v0.9.1 BETA` 新增内容
- **运行更流畅：** 85 个常用着色器现在在加载画面期间预先生成，不再在游戏途中生成；之后遇到的其他着色器会被记录，供下次启动使用（`user/carlnx_shaders.txt`）。小尺寸纹理会提前备好，30 FPS 锁帧在卡顿后也不再超过 30。
- **实验性超分（默认关闭）：** `Debug Menu → SETTINGS → Upscaler / Sharpening` 提供 **SGSR v1** 与 **FSR 1.0**（3D 场景以 67% 分辨率渲染后放大），以及 **AMD CAS**（仅锐化）。HUD、菜单和文字始终保持完整分辨率。在 Switch V2 上的一次基准测试中（掌机模式、游戏 1080p、超频），SGSR v1 将甘特桥从 `42.7` 提升到 `60.0 FPS`；受 CPU 限制的场景提升较小。
- **街机风格启动自检：** 每次启动时显示主机、系统版本、游戏文件和声音输出。10 秒后自动继续，也可按 `A` / `+` 跳过；按 `L3 + R3` 打开声音测试。如果缺少游戏文件，警告画面会列出缺失文件并发出蜂鸣声。
- **更详细的基准测试报告：** 游戏、渲染线程与 GPU 的单帧耗时、帧率的限制因素、每次长卡顿的原因，以及所用的超分模式。

### 来自 `v0.9.0 RC`
- **手柄设置界面与自动识别（Controller Setup UI & Auto-Detect）：** 全新 **Joy-Con（掌机/分离）** 与 **Pro 手柄** 可视化按键图示，动态匹配 **`MODERN`** 与 **`PS2 CLASSIC`** 方案。实时 **`AUTO`** 识别会在热插拔手柄时自动切换图示与子菜单名称（`JOY-CON SETTINGS` / `PRO CON SETTINGS`），并将左摇杆反转整合为 `INVERT LEFT STICK`（`OFF / X / Y / BOTH`）。
- **原生 `libnx` HD 震动全面重构：** 升级为双频段（低频 + 高频）HD 震动，具备平滑逐帧包络与各手柄振幅软上限，针对轻/重武器、近战、碰撞、爆炸、火车及引擎提供差异化震动反馈；新增基于视角方向的 **左右立体声（Stereo L/R）** 震动、**`VIBRATION STRENGTH`**（`LOW 50%` / `NORMAL 75%` / `STRONG 100%`）即时测试脉冲，以及暂停、HOME/休眠或切换手柄时的防卡震保护。
- **自由视角摄影与录像模式（Freecam Photo & Video Mode）：** 支持 **三脚架 / 控制 CJ 模式（`MINUS`）** 及可选 **自动追踪 CJ（`R3`）**；内置 **24 个原版 BYOA CJ 姿势**，支持动作帧微调/定格（`L + 方向键 ↑/↓`）以及世界静止时旋转 CJ 朝向（`L + 方向键 ←/→`）；支持变焦/FOV（`方向键 ↑/↓`）、镜头倾斜 Roll（`R + 方向键 ←/→`）、**时间缩放**（`1.0x / 0.5x / 0.25x / Freeze`）、**纯净无 HUD（`Y`）** 及存档安全保护（存档前自动退出，避免慢动作写入 `GTASAsf*.b`）。
- **基准测试模式（5 场景 Benchmark Mode）：** 位于 `Debug Menu → SETTINGS → Run Benchmark (5 Passes)`。包含 5 个确定性场景（格罗夫街、好麦坞、洛圣都市中心、甘特桥雨雾、拉斯维加斯大道夜景）及预热加载；采用 **GTA V 风格三区域覆盖层**（左上退出提示 `B`、右上分段实时 FPS 条 / `AVG / 1% Low / ms` / 动态流式内存条、底部大号 FPS）；**只读硬件遥测**（自动识别 Switch 型号 `V1 Erista / V2 Mariko / Lite / OLED` 或模拟器、HOS 系统版本，仅通过 `GetClockRate` 读取 CPU/GPU/RAM 频率，绝不修改 `sys-clk`）；完整结果汇总表并自动导出至 `sdmc:/switch/CarlNX/carlnx_benchmark.txt`，附带防穿地（Anti-"Blue Hell"）恢复机制。

### 来自 `v0.8.1 BETA` 与 `v0.8.0 BETA`
- **原生比例 16:9 宽屏修复：** HUD、雷达、菜单文字与暂停地图在 16:9 屏幕上保持 4:3 正常比例不再拉伸（`WIDESCREEN` 默认开启）。
- **扩展调试菜单（`L3 + R3`）：** 101 个主线任务选择、31 个剧情角色皮肤、室内场景列表、35 个传送点、主机实时时钟同步与 `Cancel Mission`。
- **自定义按键映射与可选陀螺仪瞄准：** `MODERN` / `PS2 CLASSIC` 均支持步行与载具独立改键并保存至 `settings.ini`；六轴陀螺仪瞄准适用于自由瞄准与狙击镜（默认关闭）。
- **更流畅的流式加载与极速退出：** 动态流式内存最高 128 MB、Mesa 纹理与上传缓冲复用、不到 1 秒快速返回 HOME 菜单、缺失文件诊断界面及 5 份日志轮转。
- **可选 Mod 支持（`CarlNX-Mods` — 实验性）：** 在 `v0.8.1` PC 安装器中可选配 ARM64 ASI Loader、沙盒化 CLEO5 与 ModLoader（默认关闭）。

### 配套工具与稳定基础
- **免电脑无线更新（[`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)）：** 开源 Switch 自制启动器与 SHA-256 校验 OTA 更新器，支持通过 Wi-Fi 原子替换更新 `gta_sa.nro` 并自动回滚 — 严格 BYOA。
- **片头视频与音频强化：** 基于 MIT [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) 原生解码片头视频（Switch V2 默认频率 0 丢帧）、`48000 Hz` OpenAL Soft 输出、非阻塞切台、跳跳车小游戏稳定 `30.0 FPS`、随身听模式（步行电台）与 `dr_mp3` 自定义电台。
- **掌机原生触屏与 PC 作弊码键盘：** 支持菜单/地图/调试菜单原生触控，内置 Switch `swkbd` 原生键盘输入官方 PC v1.0 作弊码。
- **核心诊断与桌面快捷方式指南：** Core-2 非阻塞 64 KB 日志、崩溃堆栈 `addr2line` 偏移、可选 SaltyNX 遥测、**Kenney CC0** 图标及本地自备密钥 NRO 转 NSP 指南（[`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)）。

---

## 📊 当前状态（`v0.9.1 BETA`）

| 组件 | 状态 | 详情 |
| :--- | :---: | :--- |
| **启动与显示** | ✅ | Title Takeover 稳定启动；自动适配 **720p 掌机 / 1080p 底座**；16:9 宽屏 HUD/雷达/地图比例正常 |
| **片头视频（`Logo.mpg` / `GTAtitles.mpg`）** | ✅ | 通过 MIT `pl_mpeg` 原生播放（Switch V2 默认频率 0 丢帧；缺失时自动跳过） |
| **实机游玩与小游戏** | ✅ | 稳定 `cdstream`；轻度超频 **58–60 FPS** / 默认频率平均 **46–52 FPS**；跳跳车锁定 **30.0 FPS**；相机相册 **142–153 ms** |
| **音频（音效、对话与电台）** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** 原生 **`48000 Hz`** 输出；非阻塞换台与室内静音卡顿已修复 |
| **随身听与自定义音乐** | ✅ | 步行电台（调试菜单 `AUDIO` 页）+ `user/User Tracks/` 支持 `.mp3`、`.ogg`、`.wav` |
| **操控、界面、陀螺仪与 HD 震动** | ✅ | 可视化 **Controller Setup UI** 与 **AUTO** 手柄识别、**`MODERN` / `PS2 CLASSIC`**、独立改键、可选 **陀螺仪**、双频段 **Stereo L/R HD 震动** |
| **自由视角摄影与录像模式** | ✅ | 三脚架 / 控制 CJ（`MINUS`）、追踪 CJ（`R3`）、**24 个原版姿势**、定格微调、变焦/倾斜、时间缩放与纯净 HUD（`Y`） |
| **基准测试与硬件遥测** | ✅ | GTA V 风格 5 场景测试（`Debug Menu → SETTINGS`）、实时 FPS/RAM 条、只读型号/HOS/频率显示、自动保存 `carlnx_benchmark.txt` |
| **启动自检画面** | ✅ | 每次启动时进行街机风格自检（10 秒，按 `A` / `+` 跳过），含声音测试（`L3 + R3`）；缺少游戏文件时显示警告画面并蜂鸣 |
| **超分 / 锐化** | 🧪 | **实验性**，默认关闭（`Debug Menu → SETTINGS`）：**SGSR v1**、**FSR 1.0**、**AMD CAS**；HUD 保持完整分辨率。已在 Switch V2 掌机模式测试，底座模式尚未测试 |
| **掌机触屏** | ✅ | 原生 C11 `libnx` 触控支持菜单、地图（拖拽/双指缩放/标点）与调试菜单；实机游玩与底座模式自动禁用 |
| **调试、作弊、换肤与刷车菜单** | ✅ | **`L3 + R3`** 呼出 — 双栏界面、`swkbd` 输入作弊码、17 个刷车作弊 + 喷气背包、快速刷车（`46` 载具）、换肤（31 剧情角色 + `RESTORE CJ`）、101 任务选择、室内与 35 传送点 |
| **存档与读取** | ✅ | 原子写入 `sdmc:/` — 完整 **8 个 PC v1.0 槽位**（`GTASAsf1..8.b`）与 `settings.ini`（100% 兼容 PC v1.0） |
| **SaltyNX / 状态监控** | ✅ | 直接输出实时 FPS 与分辨率（需 SaltyNX ≥ 0.7.0 并在 `settings.ini` 设置 `SaltyNXOverlay=1`；默认关闭） |
| **诊断日志与崩溃报告** | ✅ | Core-2 非阻塞 64 KB 日志（`user/carlnx.log`，5 份轮转）、硬件/模拟器指纹及 `__libnx_exception_handler` 偏移 |
| **PC 图形安装器（`v0.8.1`）** | ✅ | 安装器维持 **`v0.8.1`**（中英文以外支持 EN/ID、PC v1.0 校验、**Jetpack Downgrader** 链接）。首次安装后请用 **`v0.9.1 BETA`** 的 `gta_sa.nro` 覆盖 |
| **OTA 无线更新（`GantonLauncher`）** | ✅ | 配套 Switch 启动器（[`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)），免电脑 Wi-Fi 校验更新 `.nro` |
| **手动文件替换 Mod 与 GXT** | ✅ | 支持直接替换 `gta3.img`、贴图、数据与 `.gxt` 语言包 |
| **CLEO 与 ModLoader（`CarlNX-Mods`）** | 🧪 | **实验性**、默认关闭。独立仓库 [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods)（与 **FuraHan** 合作开发的 ARM64 ASI Loader、沙盒 `CLEO5` 与 `ModLoader`） |

---

## 🚀 下载与安装

> [!TIP]
> **第一次准备游戏文件，不确定如何从光盘版、Steam 或 Rockstar Games Launcher 提取 PC v1.0？** 请查看新手图文步骤指南：
>
> [![如何提取 GTA SA PC v1.0](https://img.shields.io/badge/%E6%96%B0%E6%89%8B%E6%8C%87%E5%8D%97-%E6%8F%90%E5%8F%96%E4%B8%8E%E9%99%8D%E7%BA%A7%20PC%20v1.0%20(DVD%20%7C%20Steam%20%7C%20RGL)-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white)](readme-dump_ZH.md)
>
> 其他语言：[🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

### 环境要求
- 运行 **Atmosphere 大气层 CFW** 的 Nintendo Switch
- 正版 **GTA: San Andreas PC v1.0** 完整游戏文件（含全部 16 个 `audio/streams` 音频流文件；仅 `audio` 文件夹就应 `>= 2.4 GB`）
  - *拥有正版 1.01、2.0 DVD、Steam 或 Rockstar Games Launcher 版本？* 可使用开源补丁工具 [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) 降级。
- **推荐存储：** 格式化为 **FAT32** 的 **A2 级 microSD 卡**，以获得最佳流式加载速度与系统稳定性。
- *(可选)* **SaltyNX ≥ 0.7.0** + Status Monitor / Ultrahand（需在 `settings.ini` 中设置 `SaltyNXOverlay=1`）。
- 官方仅发布 **`.nro`** 文件（不限系统版本，无密钥锁）。如需桌面图标请参考 [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)。

### 方式一：老用户直接升级（`v0.9.1 BETA` — 仅 `.nro`）
1. 从 [**`v0.9.1 BETA` GitHub Release**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) 下载 **`gta_sa.nro`**。
2. 直接覆盖 microSD 卡上的 `sdmc:/switch/CarlNX/gta_sa.nro`（游戏数据、`settings.ini` 和存档均不受影响）。
3. 通过 **Title Takeover**（按住 `R` 启动任意已安装游戏）运行 **CarlNX**。

### 方式二：新用户首次安装（Windows PC 图形安装器）
> PC 安装器沿用 **`v0.8.1`**，完成资产部署后直接替换为 `v0.9.1 BETA` 的 `.nro` 即可。
1. 从 [`v0.8.1` 发布页](https://github.com/Holymagi/CarlNX/releases) 下载 **`CarlNX_v0.8.1_BETA.zip`**，解压其中的 **`CarlNX_Installer_v0.8.1_win64.zip`**（保持 `_internal/` 与 `CarlNX_Installer.exe` 在同一目录）。
2. 运行 **`CarlNX_Installer.exe`**，选择纯净的 **GTA: San Andreas PC v1.0** 目录和目标 `sdmc:/switch/CarlNX/` 目录（可选导入 MP3 自定义电台）。
3. 下载 [**`v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) 的 **`gta_sa.nro`** 并覆盖 `sdmc:/switch/CarlNX/gta_sa.nro`。
4. 通过 **Title Takeover** 启动 **CarlNX**！

### 方式三：Switch 端免电脑无线更新（`GantonLauncher`）
游戏资产部署完成后，可直接通过 Wi-Fi 更新 `gta_sa.nro`：
1. 从 [**Holymagi/GantonLauncher Releases**](https://github.com/Holymagi/GantonLauncher/releases) 下载 **`GantonLauncher.nro`** 并放置于 `sdmc:/switch/GantonLauncher/GantonLauncher.nro`。
2. 以 **Title Takeover（Full RAM）** 启动，连接 Wi-Fi 后按 **`X` (CHECK UPDATE)** 即可安全下载并校验更新。

<details>
<summary><b>方式四：手动目录结构（点击展开）</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX v0.9.1 BETA 主程序
├── anim/                    # [必需] 来自 PC v1.0
├── audio/                   # [必需] 来自 PC v1.0 的 CONFIG, SFX, streams
├── data/                    # [必需] 来自 PC v1.0
├── models/                  # [必需] 来自 PC v1.0
├── movies/                  # [可选] 来自 PC v1.0 的 Logo.mpg 与 GTAtitles.mpg
├── text/                    # [必需] 来自 PC v1.0（GXT 语言包放于此处）
├── carlnx_install.log       # 安装器日志
├── carlnx_benchmark.txt     # 5 场景基准测试自动保存报告
└── user/
    ├── Gallery/             # 游戏内相机照片
    ├── User Tracks/         # 自定义 .mp3 / .ogg / .wav 音乐
    ├── alsoft.ini           # 自动生成的 OpenAL Soft 配置
    ├── settings.ini         # 自动生成（按键、死区、HD 震动、SaltyNX、随身听、调试菜单）
    ├── carlnx.log           # 非阻塞诊断日志（轮转：carlnx.prev.log .. prev4.log）
    ├── carlnx_shaders.txt   # 下次启动时预先生成的着色器列表（自动保存）
    └── GTASAsf1..8.b        # 存档槽位（兼容 PC v1.0）
```

</details>

### 快捷操作
- **`L3 + R3`**：呼出/关闭双栏 **调试、作弊、换肤、随身听（`AUDIO`）、自由视角与基准测试菜单**
  - **`SETTINGS → Run Benchmark (5 Passes)`**：运行 5 场景 GTA V 风格基准测试（按 `B` 安全中止）
  - **`SETTINGS → Upscaler / Sharpening`**：`OFF` / `AMD CAS` / `SGSR v1` / `FSR 1.0`（实验性）
  - **`PLAYER → Enter PC Cheat Code (Keyboard)`**：使用 Switch 原生键盘（`swkbd`）输入官方 PC v1.0 作弊码
- **自由视角摄影与录像模式** *（调试菜单 → `FREECAM`）*：
  - **`MINUS`**：切换 **镜头模式 ↔ 控制 CJ（三脚架）**（三脚架模式下按 `R3` 开关 **追踪 CJ**）
  - **`X`**：切换 **时间缩放**（`1.0x → 0.5x → 0.25x → Freeze`） | **`Y`**：开关 **纯净 HUD**
  - **`方向键 ←/→`**：切换 24 个 CJ 姿势 | **`方向键 ↑/↓`**：变焦（FOV） | **`L + 方向键 ←/→`**：旋转 CJ | **`L + 方向键 ↑/↓`**：微调姿势帧 | **`R + 方向键 ←/→`**：镜头倾斜 | **`R + 方向键 ↑/↓`**：暂停/循环姿势与重置镜头
- **Options → Controller Setup**：可视化 **Joy-Con / Pro 手柄** 图示（`AUTO` 识别）、**`MODERN` / `PS2 CLASSIC`**、**`VIBRATION STRENGTH`**、**`STICK DEADZONE`**、**`INVERT LEFT STICK`**、**`Redefine Controls`** 与 **`GYRO AIMING`**。
- **`ZL` / `ZR`**：瞄准/锁定与射击 *（步行，含狙击镜）*；线性刹车/倒车与油门 *（载具）*。

---

## 🏗️ 架构与源码编译

CarlNX 保持上游桌面端兼容，并将 Nintendo Switch（`#ifdef __SWITCH__`）代码隔离在清晰的平台层中：
- **引擎与游戏核心（`src/Game/`）**：严格使用 `-std=gnu++98` 编译，包含 `CarlNXDebugMenu`、`CarlNXWalkman`、`CarlNXTouch`、`CarlNXPose` 与 `CarlNXBenchmark`。
- **HorizonOS C11 隔离层（`port/linux/platform/switch_boot.c`, `switch_pcb.c`, `switch_saltynx.c`, `switch_diag.c`）**：通过 `extern "C"` 隔离 `libnx` 头文件、只读 `clkrst`/HOS 硬件查询、崩溃转储、`swkbd` 键盘、`48000 Hz` 音频封装、双频段 HD 震动、触屏与 SaltyNX 遥测。
- **图形、流式、视频与音频（`port/linux/`）**：SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2、`pread` + 互斥锁异步 `cdstream`、OpenAL Soft 1.21.1 + Vorbis + `dr_mp3` 与 MIT `pl_mpeg`。

### 使用 devkitPro（`devkitA64`）交叉编译 `.nro`
安装 **devkitPro**（`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`），随后在 devkitPro MSYS2 / Linux 终端运行：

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
  -DGTASA_NRO_VERSION=1.0.0-rc2

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

输出文件：`build/switch/gta_sa.nro`。代码规范与 PR 指南请参阅 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

---

## 🧩 Mod 支持常见问题
- **手动替换文件类 Mod 可用吗？**
  **可用。** 在拷贝到 Switch 前直接修改 PC v1.0 的 `models/gta3.img`、贴图、数据或 `.gxt` 语言包即可生效。*（重度 Mod 需自担风险，通常帧率在 38–45 FPS 左右。）*
- **支持 CLEO 和 ModLoader（`.asi`）吗？**
  **积极开发 / 实验性支持。** 标准 Windows x86 `.asi` 无法直接在 Switch 运行；独立项目 [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) 与 **FuraHan** 合作提供原生 ARM64 **Ultimate ASI Loader**（`CarlNX-ASI.nro`）、沙盒 **CLEO5** 与 **ModLoader**。使用前请务必备份存档并确保符号表版本匹配。

---

## 🛡️ 杀软说明与 SHA-256 校验

### `v0.9.1 BETA` 二进制文件（当前版本）
| 文件（`v0.9.1 BETA`） | 大小 | SHA-256 |
| :--- | :---: | :--- |
| `gta_sa.nro` | `12.99 MiB`（`13,622,385` 字节） | `a7c5e079ae1bdf52c1457d0310355b8328feffe2cad1089a8ac042132bd6cd4d` |
| `gta_sa.elf.symbols.txt` *（用于崩溃报告与 Mod，游玩时不需要）* | `2.80 MiB`（`2,941,059` 字节） | `683779fb757cae584b02fcb9c17a6c95d9517c12c5ffb50eee29f1852a3d197f` |

<details>
<summary><b>v0.8.1 BETA PC 图形安装器校验值与杀软误报说明（点击展开）</b></summary>

> [!NOTE]
> **`CarlNX_Installer` 误报说明：** Windows 安装器采用 **PyInstaller `--onedir --noupx`** 打包，因开源项目未购买商业代码签名证书，少数启发式杀毒引擎可能出现误报（在 Windows Defender、BitDefender、CrowdStrike、Avast、AVG、ClamAV 等主流引擎中均无报毒）。您随时可以直接审查或运行 Python 源码：[`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py)。

| 文件（`v0.8.1 BETA`） | 大小 | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *（完整包）* | `21.98 MiB` | `876af8862d256cc8588f73f7ea271c4ca3419f00aadd3c77a210ab758308ada3` |
| `CarlNX_Installer_v0.8.1_win64.zip` | `15.53 MiB` | `c8bc40bd0c40f0950d0fe6ea80789f7efa04cbb3671e7fe7f0439238fc233948` |
| `CarlNX_Installer.exe` | `3.36 MiB` | `1bbccceb4ae53cf48f8e878eb18ec9b0db78a8ddc9bc82d1db9d66b2fbacf5f1` |
| `gta_sa.nro` *（v0.8.1）* | `12.77 MiB` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *（v0.8.1，Mod 用）* | `2.78 MiB` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

</details>

---

## 🐞 已知问题
- 快速传送或在旧金山高速驾驶时偶尔因 Mesa/nouveau 纹理上传出现轻微卡顿（已通过上传缓冲池、纹理复用和 128 MB 流式预算显著缓解）。
- 自由视角三脚架模式下，狙击枪、RPG 与照相机因依赖第一人称视角而无法使用；CJ 离三脚架过远时远处细节会自然降低。
- 飞行过场动画期间若通过调试菜单炸毁客机，可能导致 HUD 和 Start 键暂时锁定，需进入其他活动重置。
- 实验性超分尚未在底座模式下测试，包括启用超分时插入或拔出底座。如遇问题，请在 `settings.ini` 中设置 `DbgUpscaler=0`。
- `CarlNX-Mods` 为实验性功能，需要匹配对应版本的符号文件。

---

## 🛠️ 开发路线图

### 进行中与后续计划
- **`v0.9.1 BETA`（更流畅的运行、启动自检与实验性超分）— `v1.0.0` 之前的最后一次功能更新**
  - [x] **着色器与纹理预备**：85 个内置着色器、玩家专属着色器列表，以及用于减少卡顿的小纹理储备
  - [x] **街机风格启动自检**：主机与游戏文件检查、声音测试，以及带蜂鸣的缺失文件警告画面
  - [x] **实验性超分（默认关闭）**：调试菜单中的 AMD CAS、SGSR v1 与 FSR 1.0 *（受 Tegra X1 硬件限制，明确跳过帧生成 FG）*
  - [x] **功能冻结**：从现在到 `v1.0.0` 只修复 Bug
- **`v1.0.0 RC1 – RC3`（发布候选版）**
  - [ ] **两个小选项（测试中）**：`Options → Display → Advanced` 中的 `VSYNC`，以及调试菜单中用于 SGSR v1 与 FSR 1.0 的 `Upscaler Mode`（QUALITY 67% / BALANCED 59% / PERF 50% / ULTRA 33%）
  - [ ] **全机型实机压力测试与 QA**：Switch V1/V2/Lite/OLED 长时间测试、主线任务、小游戏、休眠唤醒与 PC v1.0 存档兼容性验证
  - [ ] **仅修复严重阻塞 Bug**：稳定收敛，不再改动底层架构
- **`v1.0.0 Stable`（首个正式稳定版）**
  - [ ] **正式稳定版原生移植**：最终稳定版 `gta_sa.nro`、BYOA 安装器与正式发布预告片
  - [ ] **官方 `CarlNX-Mods` 配套生态**：与 **FuraHan** 联合推出原生 ARM64 沙盒 **CLEO5**、**ModLoader** 与 **Ultimate ASI Loader**
- **`v1.0.0` 之后（`v1.0.1` / `v1.2.0` 与长期探索）**
  - [ ] **`v1.0.1`**：`CText` 支持 UTF-8/GBK 中日韩多语言 + 动态 TTF 字体图集（`stb_truetype` / FreeType）
  - [ ] **`v1.2.0`**：完整 C++98 安全移植 **PlayStation 2 菜单风格** 与显示设置界面
  - [ ] **长期研究**：评估 **`deko3d`** 图形后端迁移、**Opus** 自定义音乐编码及扩展 Mod 工具链

<details>
<summary><b>已完成历史版本（v0.2.0 – v0.9.0 RC）</b></summary>

- [x] **`v0.9.0 RC`**：带自动识别的手柄设置界面、双频段与立体声 HD 震动（`VIBRATION STRENGTH`）、自由视角摄影与录像模式（24 个原版 CJ 姿势），以及带只读遥测的 5 场景基准测试
- [x] **`v0.8.1 BETA`**：16:9 宽屏比例修复、扩展调试菜单（101 任务、31 剧情皮肤、室内、35 传送点、Freecam）、128 MB 流式内存与纹理复用、秒退 HOME 菜单、5 份日志轮转与可选 `CarlNX-Mods` 安装支持
- [x] **`v0.8.0 BETA`**：步行/载具独立改键、可选六轴陀螺仪瞄准、Mesa 64 KB 上传缓冲池与手柄断连/生命周期修复
- [x] **`v0.7.0 BETA`**：Core-2 非阻塞日志与崩溃偏移、`pl_mpeg` 片头视频（0 丢帧）、跳跳车 30 FPS 缓存、`48000 Hz` OpenAL 封装、非阻塞换台、`swkbd` 作弊码键盘与 `SPAWNER` 分页
- [x] **`v0.6.0 BETA`**：双栏调试/作弊菜单、换肤器、随身听模式、掌机原生触屏、`ES2Shader::Select()` 越界修复与 NRO 转 NSP 指南
- [x] **`v0.5.0 BETA`**：室内静音卡顿修复、`alsoft.ini`、`MODERN`/`PS2 CLASSIC` 切换、SaltyNX 遥测与 `--onedir` 安装器
- [x] **`v0.2.0 – v0.4.1 BETA`**：Switch 实机启动、8 槽原子存档、OpenAL Soft + Vorbis、`dr_mp3`、Kenney 图标、HD 震动、稳定 `cdstream` 与双语图形安装器

</details>

---

## 🐛 问题反馈
提交崩溃、卡顿或音频问题时，请附上：
1. Switch 机型、系统/大气层版本、microSD 卡信息及频率配置（默认或超频）。
2. 清晰的复现步骤。
3. `sdmc:/switch/CarlNX/user/` 下的 `carlnx.log`（崩溃时附上 `carlnx.prev.log` 与大气层崩溃日志），性能问题可附带 `sdmc:/switch/CarlNX/carlnx_benchmark.txt`。

---

## 🤝 社区、支持与致谢

欢迎 **实机测试者** 与 **C++ / Switch 自制软件开发者** 加入！提交 PR 前请先阅读 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

- **配套 OTA 更新中心（`GantonLauncher`）**：[https://github.com/Holymagi/GantonLauncher](https://github.com/Holymagi/GantonLauncher)
- **Discord** *（Ganton Project / NS3DX+ / CarlNX）*：[https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp 群组**：[https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **WhatsApp 频道**：[https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **自愿赞助（Tako）**：[https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — 支持 **印尼及国际支付**（银行卡、QRIS、电子钱包）*（完全自愿 — CarlNX 永远免费开源）*

### 致谢
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — GTA: San Andreas PC v1.0 上游 C++ 反编译项目
- **devkitPro / libnx** — Nintendo Switch 自制工具链
- **OpenAL Soft** — 音频播放后端
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — MIT 单头文件 MPEG-1/MP2 片头视频解码器
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX 与 Status Monitor Overlay 协议
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS 与 FSR 1.0**（`MIT`）和 **[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr)（Qualcomm）**（`BSD-3-Clause`）— 实验性超分所用着色器（[`docs/third-party.md`](docs/third-party.md)）
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch 按键图标（`CC0`）
- **dr_mp3 (mackron)** — 自定义音乐 MP3 单头文件解码器
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — 开源补丁式 PC v1.0 降级工具（仅外链推荐，未内置）
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — 主开发者、Switch 平台移植与维护
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — 联合开发与实机测试（GInput、日志参考与 **`CarlNX-Mods`** ARM64 移植）
- **测试者与社区成员** — **Poro**、**Makiii**、**wwwwwe4331**、**Young Fellas**、**Rain (`rainftp`)**、**multifucctional**、**TwinFauza**、**StevensND**、**Maulana Alif Ramadhan** 及 Ganton Project / NS3DX+ / CarlNX 社区全体成员
- **Claude** — AI 贡献者（移植、架构、排错与代码协助）
- **Gemini** — AI 贡献者（排错、遥测日志分析、版本规划与文档撰写）

---

## 📄 许可证

- **CarlNX (Project Ganton)** Nintendo Switch 平台层（`port/linux/`）、构建脚本、BYOA 安装器（`tools/installer/`）与文档：
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **上游引擎基础（`sa_modern`）**：基于 **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** 及其贡献者。

本仓库所有原创源码与工具均依据 **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** 协议开源 — 详见 [LICENSE](LICENSE)。本许可证不包含 Rockstar Games / Take-Two Interactive 的任何原始游戏资产（**严格 BYOA**），第三方库与素材保留其各自原有许可证。
