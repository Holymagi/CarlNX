<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX 标志" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <b>🇨🇳 中文</b> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>开源原生 Nintendo Switch (HorizonOS / ARM64) 平台移植版《侠盗猎车手：圣安地列斯》(PC v1.0)</b><br>
  基于 C++98 / C11 (<code>libnx</code>)、<code>OpenGL ES 3.2 (Mesa)</code> 与 <code>OpenAL Soft</code> 构建 — 依托 <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> 匹配反编译项目。
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/发布版本-v0.8.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.8.1 BETA">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/OTA%20更新器-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/开源协议-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/平台-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/政策-100%25%20免费%20%7C%20BYOA-blue?style=for-the-badge" alt="免费与 BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-加入社区-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/赞助支持-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="通过 Tako 赞助">
  </a>
</p>

<p>
  <a href="#-下载与安装">下载与安装</a> •
  <a href="#-当前状态v080-beta">当前状态</a> •
  <a href="#-架构与源码编译">源码编译</a> •
  <a href="#-mod-支持常见问题">Mod 问答</a> •
  <a href="#-杀毒软件误报说明与-sha-256-校验">SHA-256</a> •
  <a href="#-开发路线图">路线图</a> •
  <a href="#-社区支持与致谢">致谢</a> •
  <a href="#-开源协议">协议</a>
</p>

</div>

---

> [!WARNING]
> **免责声明、BYOA 与反盗版政策**
> - **100% 免费、非商业且开源（`GPL-3.0-or-later`）：** 切勿为 CarlNX 付费，也不要将其置于付费墙或广告短链后重新分发。
> - **严格遵守 BYOA（自备游戏资源）：** 本仓库及 GitHub Releases 中不包含任何 Rockstar Games / Take-Two Interactive 的受版权保护游戏资产、可执行文件、`.nsp` 安装包或 `prod.keys`。您必须自行提供合法获取的 **GTA: San Andreas PC v1.0** 游戏文件。
> - **支持范围：** 仅针对经验证的纯净 PC v1.0 安装环境提供故障排查支持。盗版或重度魔改版本风险自负（**DWYOR**）。
> - *"NX"* 仅指 **Nintendo Switch**（任天堂主机开发代号），与任何其他组织无关。

> [!IMPORTANT]
> **必须使用 Title Takeover（完整内存模式）：** 启动已安装的 Switch 游戏时请务必按住 **`R`** 键进入 Homebrew Menu 以获取 **完整 RAM 权限**。**不支持 Applet 模式（相册模式）。**

---

## ✨ 亮点特性（`v0.8.1 BETA`）

### `v0.8.1 BETA` 新增内容
- **正确的 16:9 宽屏：** HUD、雷达、菜单文字与暂停地图保持 4:3 比例，不再被拉伸。`WIDESCREEN` 现在默认开启；关闭后恢复旧的拉伸效果。
- **更完整的调试菜单（`L3 + R3`）：** 101 个剧情任务、31 个剧情角色皮肤、游戏内室内场景、35 个传送点、**Freecam** 自由视角，以及跟随主机时间的时钟。`Skip Mission` 更名为 `Cancel Mission`，因为该选项一直是以失败结束任务。
- **更流畅的流式加载：** 在完整内存模式下，流式加载最多可使用 128 MB（此前为 50 MB），已删除贴图的内存会被重复利用。扩大后的出入口池仍保持 PC v1.0 存档格式。
- **更快退出与更安全的启动：** 从 Title Takeover 或 forwarder 退出时，不到一秒即可直接返回 HOME 菜单。若缺少游戏文件，屏幕会列出缺失文件，而不再停在黑屏。
- **PC 安装器可选 Mod 支持（实验性）：** 通过独立的 [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) 包安装 ASI Loader、ModLoader 与 CLEO，默认关闭。
- **诊断：** 保留最近五份日志，并能更可靠地识别模拟器环境。新安装默认关闭 SaltyNX 悬浮窗数据上报。

### 来自 `v0.8.0 BETA`
- **自定义按键映射：** `MODERN` 与 `PS2 CLASSIC` 布局均支持步行与载具独立映射，可在游戏内直接设置，Switch 按键图标随布局同步更新，并保存至 `settings.ini`。
- **可选陀螺仪瞄准：** 支持自由瞄准与瞄准镜武器（默认关闭），可调节灵敏度（`50–300%`）与 Y 轴反转；不影响步行、驾驶与锁定瞄准。
- **贴图上传缓冲池：** 复用不超过 64 KB 的 Mesa 上传缓冲区，减少流式加载与区域切换时的卡顿。
- **手柄与生命周期修复：** 手柄断开后会释放其输入，所有手柄断开时游戏自动暂停，HOME 挂起与退出处理更加干净。
- **换肤与音频修复：** 蹲下时换肤不再导致无法移动，音轨解码会在结尾处正确停止。

### 来自 `v0.7.0 BETA`
- **诊断日志与崩溃报告全面重构：** 核心 2 上的非阻塞 64 KB 内存日志记录器（消除每 10 秒刷新 SD 卡导致的卡顿）、保护隐私的 Switch 硬件/模拟器指纹、启动配置/路径审计、完整的 `stderr`/OpenAL/GL/对象池错误捕获，以及带 `.nro` 相对 `addr2line` 偏移量和 32 条面包屑轨迹的 `__libnx_exception_handler` 崩溃转储。
- **开场启动视频恢复：** 集成轻量级 MIT 协议 [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg)（`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`）原生播放用户提供的 `movies/Logo.mpg` 与 `movies/GTAtitles.mpg`，保持画面比例黑边、150 ms 防摇杆漂移松键跳过（忽略摇杆）、按 HOME 退出时干净清理资源，缺失文件时自动单行回退（已在 Switch V2 默认掌机频率下验证 **0 丢帧**）。
- **帧率平滑度与音频打磨：** 跳跳车/节奏小游戏 SD 音轨头缓存（10 个统计窗口稳定 **锁定 `30.0 FPS`**，此前为 16–17 FPS；503,281 次调用仅 91 次 SD 读取）、非阻塞电台切台（**`openal main=0 ms`**，此前卡顿 1.3–1.4 秒）、Switch 原生 **`48000 Hz`** OpenAL SDL 输出包装、相机图库单次原地回读（`142–153 ms`，相比此前 1.1 秒冻结提速约 6.5 倍）、`rq_wait` 性能剖析（证实驾驶/传送时着色器编译耗时 `0 ms`）以及休眠/唤醒时间差过滤（`>= 10 s` 记录为 `[Lifecycle] Suspended`）。
- **原生 PC 秘籍键盘与快捷刷车器：** C11 `libnx` `swkbd` 原生键盘支持输入官方 PC v1.0 秘籍代码（32 字符单行字母数字、关闭键盘后 250 ms 防误触、`TIMES_CHEATED` 反馈、绝不记录输入文本）、全部 **17 个官方 PC 载具秘籍** + 喷气背包快捷方式（修复 Monster `556`、Hotring A/B `502`/`503` 及 Tanker 附带拖车 `CCheat::TankerCheat()`），以及全新的调试菜单 **`SPAWNER`** 标签页（涵盖 `46` 个经验证的 `ModelIds.h` ID：摩托车含 BMX、热门汽车含 Patriot 以及飞机/船只）。
- **公开版 PC 图形化安装器（`v0.7.0`）：** 更新 Windows `--onedir` `.zip` 压缩包（`15.61 MiB`）、**Tako** 赞助链接（支持印尼及国际银行卡、QRIS、电子钱包）、将失效的旧版降级工具链接替换为开源补丁式 [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)（支持正版 1.01、2.0 DVD、Steam、Rockstar Games Launcher），并更新 `splash_nvidia_qr.jpeg` 防诈骗声明。

### 配套启动器与稳定基础
- **免 PC 无线 OTA 更新（[`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)）：** 开源 PS4 风格 Switch 自制启动器与 SHA-256 校验自动更新工具。通过 Wi-Fi 直接更新 `gta_sa.nro`，支持原子替换与自动回滚 — 严格遵守 BYOA（绝不触碰游戏资产或存档）。
- **双栏调试、秘籍与换肤菜单（`L3 + R3`）：** 支持实时场景/皮肤预览、分类 `CCheat` 秘籍、**NPC 生成器与安全主角换肤**（`RESTORE CJ`）及 `settings.ini` 持久化保存。
- **步行收音机（“Walkman 模式”）与自定义音乐加固：** 通过 **`AUDIO`** 标签页复用原生电台流实现步行听歌（无需额外 OpenAL 声道），支持上下车衔接（`RS_POLICE_BAND` 回退）、快速切歌保护与 `GetBeatInfo` 崩溃/帧率修复。
- **原生掌机触屏导航：** 基于 `hidGetTouchScreenStates()` 支持暂停/主菜单、大地图（拖动平移、双指缩放、长按标点）、调试菜单与跳过开场动画 — 正常游玩及底座模式下严格禁用，并隐藏 PC 鼠标指针。
- **渲染队列、音频与遥测加固：** 修复 `ES2Shader::Select()` 堆溢出（2,048 字节预留 + 动态扩容）、修复室内静音卡顿、2D 圆形摇杆死区 + `MODERN`/`PS2 CLASSIC` 按键切换、原生 C11 **SaltyNX / Status Monitor** 帧率与分辨率监控、HD 震动、**Kenney CC0** Switch 按键图标，以及本地自备密钥 NRO 转 NSP 桌面快捷方式指南（[`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)）。

---

## 📊 当前状态（`v0.8.1 BETA`）

| 模块 | 状态 | 说明 |
| :--- | :---: | :--- |
| **启动与显示** | ✅ | 通过 Title Takeover 稳定启动；自动适配 **掌机 720p / 底座 1080p**；HUD、菜单与地图在 16:9 下保持正确比例；原生 RenderWare 启动画面 |
| **开场视频（`Logo.mpg` / `GTAtitles.mpg`）** | ✅ | 使用固定版本 MIT `pl_mpeg` 原生播放（Switch V2 默认频率 0 丢帧；缺失时 BYOA 安全回退） |
| **游戏实机 / 自由漫游与小游戏** | ✅ | 稳定的 `cdstream`（`pread` + 互斥锁）；修复渲染队列溢出；**58–60 FPS**（轻度超频）/ **平均 46–52 FPS**（默认频率）；跳跳车锁定 **30.0 FPS**；相机图库 **142–153 ms** |
| **音频（音效、对话与电台）** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** 直接读取 PC v1.0 `audio/`；原生 **`48000 Hz`** 输出；非阻塞切台（`openal main=0 ms`）并修复室内静音卡顿 |
| **Walkman 模式（步行电台）** | ✅ | 步行时复用原生电台流（调试菜单 `AUDIO` 页），进入室内自动让位环境音，载具衔接并保存至 `settings.ini` |
| **自定义电台（User Tracks）** | ✅ | 支持 `user/User Tracks/` 中的 `.mp3`（`dr_mp3` + 寻址表）、`.ogg`、`.wav`；防快速切歌崩溃及 `GetBeatInfo` 修复 |
| **掌机触屏操作** | ✅ | 原生 C11 `libnx` 触控支持暂停/主菜单、地图（平移/缩放/标点）与调试菜单；隐藏 PC 光标；游玩中及底座模式禁用 |
| **调试、秘籍、换肤与刷车菜单** | ✅ | 按 **`L3 + R3`** 呼出双栏面板，支持 `swkbd` 输入 PC 秘籍、17 个载具秘籍 + 喷气背包、**快捷刷车器**（`46` 个验证 ID）、**NPC 生成与安全换肤**（`RESTORE CJ`）、**任务选择器**（101 个）、剧情角色（31 个）、**室内场景**、35 个传送点与 **Freecam** |
| **存档 / 读档与覆盖** | ✅ | 原子化 `sdmc:/` 读写 — 支持全部 **8 个 PC v1.0 存档槽**（`GTASAsf1..8.b`）及 `settings.ini`（100% 兼容 PC v1.0） |
| **操控、战斗与震动** | ✅ | 2D 圆形摇杆死区、**`MODERN` / `PS2 CLASSIC`** 布局切换、校准线性 `ZL`/`ZR` 扳机、HD 震动、Switch 图标及狙击镜武器支持、分模式按键映射与可选陀螺仪瞄准 |
| **SaltyNX / Status Monitor** | ✅ | 直接从 `gta_sa.nro` 在 Status Monitor / Ultrahand 中实时显示 FPS 与分辨率（`720p`/`1080p`，需 SaltyNX ≥ 0.7.0 并在 `settings.ini` 中设置 `SaltyNXOverlay=1`；自 `v0.8.1` 起默认关闭） |
| **诊断日志与崩溃报告** | ✅ | 核心 2 非阻塞 64 KB 日志（`user/carlnx.log` / `carlnx.prev.log`，保留五份）、硬件/模拟器指纹、休眠过滤及 `__libnx_exception_handler` `addr2line` 偏移量 |
| **PC 图形化安装器（`v0.8.1`）** | ✅ | **中英双语说明 / EN & ID 界面** Windows `--onedir` `.zip`（`19.08 MiB`），含 PE 元数据、PC v1.0 与 16 个音频流（`>= 2.4 GB`）校验、**Tako**、**Jetpack Downgrader**、防诈骗 `loadscs.txd` 补丁、可选安装 `CarlNX-Mods` |
| **无线 OTA 更新（`GantonLauncher`）** | ✅ | 配套 Switch 启动器（[`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)），支持通过 Wi-Fi 免 PC 下载并校验 SHA-256 的 `.nro` 更新 |
| **PS2 视觉特效** | ✅ | 可选纯资源包（`timecyc.dat`、`SEABED.IPL`、`effects.fxp`、`effectsPC.txd`）— 零帧率损耗 |
| **手动 Mod 与 GXT 汉化/语言包** | ✅ | 支持直接替换文件类 Mod（`gta3.img`、贴图、数据文件、`.gxt` 语言包） |
| **CLEO 与 ModLoader（`CarlNX-Mods`）** | 🧪 | **实验性**，可选，默认关闭。独立的 [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) 包（与 **FuraHan** 联合开发的 ASI Loader `CarlNX-ASI.nro`、沙盒化 ARM64 `CLEO5` 与 `ModLoader`），可由 PC 安装器安装；原版 `gta_sa.nro` 保持纯净 |

---

## 🚀 下载与安装

### 环境要求
- 运行 **Atmosphere（大气层）CFW** 的 Nintendo Switch
- 原版 **GTA: San Andreas PC v1.0** 游戏文件（需包含全部 16 个 `audio/streams` 文件，`>= 2.4 GB`）
  - *拥有正版 PC 1.01、2.0 DVD、Steam 或 Rockstar Games Launcher 版本？* 可使用开源补丁式 [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) 降级至 v1.0（安装器内亦提供链接）。
- **推荐存储：** 格式化为 **FAT32** 的 **A2 级 microSD 卡**，以获得最佳随机读取速度与 HorizonOS 稳定性
- *（可选）* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand，用于查看实时 FPS 与分辨率（需在 `settings.ini` 中设置 `SaltyNXOverlay=1`）
- 官方仅发布 **`.nro`** 文件（不依赖特定系统固件且无密钥锁定）。如需桌面快捷方式，请参考本地自备密钥指南：[`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)。

### 方式一：PC 图形化安装器（推荐首次安装 — Windows）
1. 前往 [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) 下载并解压 **`CarlNX_v0.8.1_BETA.zip`**，内含 **`gta_sa.nro`**、**`gta_sa.elf.symbols.txt`**（仅 Mod 需要）与 **`CarlNX_Installer_v0.8.1_win64.zip`**。
   - 请同时解压 **`CarlNX_Installer_v0.8.1_win64.zip`**，并确保 `_internal/` 文件夹与 `CarlNX_Installer.exe` 位于同一目录下（不要单独移动 `.exe`）。
   - *从旧版本升级？* 只需用新的 `gta_sa.nro` 覆盖 `sdmc:/switch/CarlNX/gta_sa.nro`（或使用**方式二：GantonLauncher**），无需重新安装全部资源。
2. 运行 **`CarlNX_Installer.exe`**（支持界面实时切换 **EN / ID**，自动检测同级目录或 `switch/CarlNX/` 中的 `gta_sa.nro`）。
3. 选择原版 **GTA: San Andreas PC v1.0** 文件夹以及 Switch SD 卡目标路径（`sdmc:/switch/CarlNX/`）。
   - *提示：* 安装器会自动为复制到 SD 卡的 `models/txd/loadscs.txd` 打上 CarlNX 启动水印、防诈骗声明与 1:1 社区二维码补丁（绝不修改您的原始 PC 文件）。
4. *（可选）* 勾选 **PS2 Visual Effects** 和/或选择您的 **MP3 User Tracks** 文件夹。
   - *（实验性）* 如需 Mod，请从 [**CarlNX-Mods Releases**](https://github.com/Holymagi/CarlNX-Mods/releases) 下载 **`CarlNX-Mods_v0.8.1.zip`** 并解压到安装器文件夹旁边，先备份 `switch/CarlNX/user/`，再勾选 **Install CarlNX-Mods**。之后启动 **CarlNX (mods)**；普通 CarlNX 图标仍以无 Mod 方式启动游戏。
5. 确认 `sdmc:/switch/CarlNX/gta_sa.nro` 已就位，随后通过 **Title Takeover（按住 R 启动任意游戏）** 运行 **CarlNX**！

### 方式二：直接在 Switch 上免 PC 更新（`GantonLauncher`）
当 PC v1.0 游戏资源安装完成后，日后更新 `gta_sa.nro` 无需再连接电脑：
1. 从 [**Holymagi/GantonLauncher Releases**](https://github.com/Holymagi/GantonLauncher/releases) 下载 **`GantonLauncher.nro`**。
2. 将其放入 `sdmc:/switch/GantonLauncher/GantonLauncher.nro`（可通过电脑、手机 FTP/FTPD 或 OTG 读卡器传输）。
3. 通过 **Title Takeover（完整内存模式）** 打开 **GantonLauncher**，连接 Wi-Fi 后按 **`X`（检查更新）** 即可安全下载并安装经 SHA-256 校验的最新版 `.nro`，绝不触碰游戏资源与存档。

<details>
<summary><b>方式三：手动目录结构（点击展开）</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX 自制程序主文件
├── gta_sa.elf.symbols.txt   # [仅 Mod 需要] 必须与 gta_sa.nro 来自同一版本
├── anim/                    # [必需] 来自 PC v1.0
├── audio/                   # [必需] 来自 PC v1.0 的 CONFIG、SFX、streams
├── data/                    # [必需] 来自 PC v1.0
├── models/                  # [必需] 来自 PC v1.0
├── movies/                  # [可选] 来自 PC v1.0 的 Logo.mpg 与 GTAtitles.mpg（原生 pl_mpeg 播放）
├── text/                    # [必需] 来自 PC v1.0（GXT 语言包放于此处）
├── carlnx_install.log       # 由 CarlNX 安装器生成
└── user/
    ├── Gallery/             # 游戏内相机照片
    ├── User Tracks/         # 自定义 .mp3 / .ogg / .wav 音乐
    ├── alsoft.ini           # 自动生成的 OpenAL Soft 配置
    ├── settings.ini         # 自动生成的设置（按键、死区、SaltyNX、Walkman、调试菜单）
    ├── carlnx.log           # 非阻塞运行诊断日志（较旧的日志：carlnx.prev.log、carlnx.prev2-4.log）
    └── GTASAsf1..8.b        # 存档槽位（100% 兼容 PC v1.0）
```

</details>

### 常用按键操作
- **`L3 + R3`**：打开 / 关闭双栏 **调试、秘籍、换肤、Walkman（`AUDIO`）与快捷刷车（`SPAWNER`）菜单**
  - 在 **`PLAYER`** 标签页选择 **`Enter PC Cheat Code (Keyboard)`** 可调出 Switch 原生键盘（`swkbd`）输入官方 PC v1.0 秘籍
- **掌机触屏**：点按暂停/主菜单与滑块；地图界面支持拖动平移、双指捏合缩放、长按设置标记点；调试菜单支持点选与滑动滚动
- **Options → Controller Setup**：切换 **`MODERN`** / **`PS2 CLASSIC`** 操控布局并调节 **`STICK DEADZONE`**（`10% / 14% / 18% / 22%`）
- **Options → Controller Setup → Redefine Controls**：分别重新映射步行与载具按键
- **Options → Controller Setup → Joypad Settings**：开启 **`GYRO AIMING`** 并调节 **`GYRO SENSITIVITY`** / **`GYRO INVERT Y`**
- **`ZL` / `ZR`**：瞄准 / 锁定（含三段三角形 NPC 血量指示）与开火 *（步行，支持瞄准镜武器）*；线性刹车/倒车与油门 *（载具）*
- **`L` / `R` / `A`（载具）**：左看（`L`）、右看（`R`）、后视（`L + R`）、手刹（`A`）

---

## 🏗️ 架构与源码编译

CarlNX 在保留上游桌面端兼容性的同时，将 Nintendo Switch（`#ifdef __SWITCH__`）相关代码隔离到清晰的平台层：
- **引擎与游戏核心（`src/Game/`）：** 严格遵循 `-std=gnu++98` 编译（与 `sa_modern` 一致），包含 `CarlNXDebugMenu`、`CarlNXWalkman` 与 `CarlNXTouch`。
- **HorizonOS C11 隔离层（`port/linux/platform/switch_boot.c`、`switch_saltynx.c`、`switch_diag.c`）：** 将 `libnx` 头文件、硬件指纹查询、`__libnx_exception_handler` 崩溃转储、`swkbd` 秘籍键盘（`PortSwitchShowCheatKeyboard()`）、`SDL_OpenAudioDevice` `48000 Hz` 包装、`HidVibrationDeviceHandle` HD 震动、`hidGetTouchScreenStates()` 触控轮询及 SaltyNX IPC/共享内存遥测全部封装在 `extern "C"` 接口后，避免 C++98/C11 ABI 冲突。
- **图形、流式读取、视频与音频（`port/linux/`）：** SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2（加固统一缓冲区预留与动态扩容的 RWMBR）、`pread` + 互斥锁异步 `cdstream`、OpenAL Soft 1.21.1（`ALSOFT_CONF`）+ Vorbis + `dr_mp3` 自定义音乐，以及用于开场视频的固定版 MIT `pl_mpeg`（`port/linux/movie/`）。
- **开源 BYOA 工具（`tools/installer/`）：** 可公开审计的 Python（`CustomTkinter` + `Pillow`）`--onedir` 安装器（`build_public.ps1`、`version_info.txt`、`v0.8.1`、Tako 与 Jetpack Downgrader 链接）及 RenderWare `.txd` 启动图补丁工具（`carlnx_txd_patcher.py`）。

### 使用 devkitPro（`devkitA64`）交叉编译 `.nro`
安装 **devkitPro**（`switch-dev`、`switch-sdl2`、`switch-mesa`、`switch-openal`、`switch-libvorbis`、`switch-libpng`、`switch-libjpeg-turbo`、`switch-zlib`），然后在 devkitPro MSYS2 / Linux 终端中运行：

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

生成文件位于 `build/switch/gta_sa.nro`。代码规范、分支流程与 PR 指南请参阅 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

---

## 🧩 Mod 支持常见问题
- **直接替换文件的手动 Mod 能用吗？**
  **可以。** 在复制到 Switch 之前，直接对 PC v1.0 游戏文件应用 `models/gta3.img` 皮肤/载具替换、贴图修改、数据调整以及自定义 `.gxt` 语言包均可生效。*（重度 Mod 属于 DWYOR，通常帧率在 38–45 FPS 左右。）*
- **支持 CLEO 和 ModLoader（`.asi`）吗？**
  **支持，作为可选的实验性附加组件。** 标准 Windows x86 `.asi` 插件无法在 Switch 上运行，因此独立仓库 [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) 提供了与 **FuraHan** 合作开发的原生 ARM64 移植版 **Ultimate ASI Loader**（`CarlNX-ASI.nro`）、**CLEO5**（沙盒限定在 CarlNX 目录内）与 **ModLoader**。自 `v0.8.1` 起可由 PC 安装器安装（见**方式一**）。请先备份存档。每个包只适用于其对应版本的 `gta_sa.nro` 与 `gta_sa.elf.symbols.txt`。

---

## 🛡️ 杀毒软件误报说明与 SHA-256 校验

> [!NOTE]
> **`CarlNX_Installer` 误报说明：** 自 `v0.5.0` 起，Windows 安装器改用 **PyInstaller `--onedir --noupx`** 打包为纯净 `.zip`，填充了完整的 PE `FileVersionInfo` 元数据并精简了无关原生模块。由于属于无付费代码签名证书的开源构建，VirusTotal 上个别激进的启发式引擎仍可能误报 `CarlNX_Installer.exe`（此前 `v0.5.0` 版本在 **SentinelOne Static ML** 及 `BitDefender`、`CrowdStrike`、`Avast`、`AVG`、`Windows Defender`、`ClamAV` 等主流安全软件中均报 **未检出/安全**）。
> 您随时可以直接查阅或运行开源 Python 源码：[`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) 与 [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py)。

| 文件（`v0.8.1 BETA`） | 大小 | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *（整合包）* | `25.74 MiB` | `ce15a707d2d90f6e595dcab6a5691375d77a1b1944b5d16466af12e34105016c` |
| `CarlNX_Installer_v0.8.1_win64.zip` *（整合包内）* | `19.08 MiB` | `74e1375c80a8c3466abbc86ed23bdf10d8dc0f5db2fd3cdd94f41d96214fbb51` |
| `CarlNX_Installer.exe` *（安装器 ZIP 内）* | `3.36 MiB` | `29b50efffe9fbd76f978cabdad0f0579edbf771bd2abde4fa5072e37cbde891b` |
| `gta_sa.nro` *（整合包内）* | `12.77 MiB` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *（整合包内，供 Mod 使用）* | `2.78 MiB` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

---

## 🐞 已知问题
- 快速传送或高速驾车穿过圣菲耶罗（San Fierro）时偶发短暂顿挫，系 Mesa/nouveau 贴图与缓冲区上传所致（`rq thread:` 剖析已确认驾驶/传送期间着色器编译为 `0 ms/0`）— `v0.8.0` 的上传缓冲池以及 `v0.8.1` 的贴图复用与更大的流式预算已有所改善。
- 后台线程首帧音频轻微延迟，以及极少数过场动画/休眠恢复后的 `draws=` 峰值，将在 `v0.8.x` 稳定周期中持续跟进。
- 在飞行过场动画中通过调试菜单炸毁客机，可能导致 HUD 与 Start 键被锁定，直到其他活动（例如射击场）将其重置。
- `CarlNX-Mods` 仍属实验性功能：可能导致游戏崩溃或损坏存档，帧率也可能低于无 Mod 时。

---

## 🛠️ 开发路线图

### 进行中与后续计划
- **`v0.8.0 BETA`（操控、体感陀螺仪与原版功能冻结）**
  - [x] **自定义按键映射**：步行与载具模式独立映射，持久化至 `settings.ini` 并动态同步 Switch 按键图标
  - [x] **可选陀螺仪体感瞄准**：C11 `libnx` 六轴传感器瞄准（`HidSixAxisSensorState`，默认关闭），支持自由瞄准与狙击镜武器
  - [x] **核心打磨与 GLES 上传缓冲池**：经 Switch V1/V2 多小时实机验证稳定 58–60 FPS、节奏头缓存以及供 `CarlNX-Mods` 使用的 `gta_sa.elf.symbols.txt`
  - [x] **最终发布同步**：公开 GPL-3.0 源码/标签同步，并在 GitHub Releases 附带独立 `gta_sa.nro`（供 `GantonLauncher` OTA 使用）与 `.symbols.txt`
- **`v0.8.1 BETA`（宽屏修复、稳定性优化、社区功能与 Mod 安装器集成）**
  - [x] **内存与流式加载稳定性审计**：扩大 `CEntryExit` 池（PC v1.0 存档格式不变）、最高 128 MB 的流式预算、贴图复用以及更大的 GLES 上传缓冲池
  - [x] **原生 16:9 宽屏修复（Widescreen Fix）**：修复 Switch 16:9 屏幕上的 HUD、雷达、武器图标与文字比例缩放
  - [x] **任务选择器与过场/剧情角色皮肤**：在调试菜单中支持直接跳转主线任务，并为安全换肤器扩展专属剧情/过场人物模型
  - [x] **安装器可选集成 `CarlNX-Mods` 与 OTA 分发**：在 PC 图形化安装器中开放可选 ASI Loader + 沙盒 CLEO5 + ModLoader 安装（校验 `.symbols.txt`），并同步发布独立 `.nro` 供 `GantonLauncher` OTA 更新
  - [x] **诊断日志与社区修复**：5 份日志轮换、减少无效缺失文件警告、修复存档日志输出及 `v0.8.0` 后续问题修复
- **`v0.8.2 BETA`（前端优化与安全退出加固）**
  - [ ] **音频线程安全退出加固**：专案修复并实机验证退出游戏时的音频线程干净回收
  - [ ] **前端与核心稳定性打磨**：持续推进符合 C++98 规范的菜单、设置与流式稳定性改进
- **`v0.9.0 RC`（候选发布版 1 — 1.0 前功能冻结）**
  - [ ] **1.0 前功能冻结**：锁定原版核心特性
  - [ ] **全流程主线与小游戏实机 QA 扫雷**：覆盖 Switch V1/V2/Lite（默认频率与超频）、电台/Walkman、陀螺仪、宽屏修复与 100% PC v1.0 存档兼容验证
  - [ ] **Mod 生态 ABI 稳定化**：冻结面向 `CarlNX-Mods`（`CarlNX-ASI.nro`、CLEO5、ModLoader）的符号与头文件基线
- **`v0.9.1 RC`（候选发布版 2 — 正式版前最终打磨）**
  - [ ] **RC 回归与边界问题修复**：解决 `v0.9.0 RC` 实机压力测试中发现的最后问题
  - [ ] **安装器与发布包最终核验**：正式版发布前完成原版与可选 `CarlNX-Mods` 套件端到端验证
- **`v1.0.0 Stable`（首个正式稳定版与配套 Mod 生态）**
  - [ ] **稳定原版 `gta_sa.nro` 基线**：面向生产环境的原生 Switch 移植版，100% 兼容 PC v1.0 存档
  - [ ] **官方 `CarlNX-Mods` 配套发布**：与 **FuraHan** 联合推出沙盒化原生 ARM64 **CLEO5**、**ModLoader** 与 **Ultimate ASI Loader**（`CarlNX-ASI.nro`）
- **`v1.0.1`（CJK / 多语言字体支持）**
  - [ ] 为 `CText` 增加 UTF-8/GBK 编码支持与动态 TTF 字体图集（`stb_truetype` / FreeType）
- **`v1.2.0`（PS2 菜单风格）**
  - [ ] 面向 C++98 安全回溯移植 **PlayStation 2 菜单风格** 与显示设置布局（含安全 GXT 回退）
- **长期研究方向**
  - [ ] 评估迁移至 **`deko3d`** 图形后端、自定义电台 **Opus** 编码支持及 `CarlNX-Mods` 进阶工具链

<details>
<summary><b>已完成版本（v0.2.0 – v0.7.0 BETA）</b></summary>

- [x] **`v0.2.0 BETA`**：修复新游戏崩溃、实机启动、原子化 8 槽 `sdmc:/` 存档、OpenAL Soft + Vorbis 音频、`dr_mp3` 自定义音乐、手柄锁定 + Kenney Switch 图标、`carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**：原生 `libnx` HD 震动、稳定版 `cdstream`（`pread` + 互斥锁）、修复 `CAETrackLoader` 重复释放、干净退出至 `hbmenu` / 主界面
- [x] **`v0.4.0 BETA`**：双语（**EN / ID**）Windows 图形化安装器、可选纯资源 **PS2 视觉特效**、双栏 **调试与秘籍菜单**（`L3 + R3`）、三段三角形 NPC 锁定血量指示、验证 GXT 本地化支持、8 小时以上压测稳定
- [x] **`v0.4.1 BETA`**：修复调试菜单输入穿透、分离载具 `R`/`A` 控制并自动迁移、修复理发店/改装店/赌注提示、狙击镜开火（`ZL` + `ZR`）及快速开火音效修复、统一 `0.4.1` 版本与 `carlnx.prev.log` 轮换、原生 RenderWare 启动图与 BYOA TXD 1:1 清晰社区二维码、`--noupx` 安装器
- [x] **`v0.5.0 BETA`**：修复室内约 2.8 秒静音卡顿及电台名称日志、`alsoft.ini` OpenAL 配置、`dr_mp3` 寻址表、2D 圆形死区与 `MODERN`/`PS2 CLASSIC` 切换、校准线性 `ZL`/`ZR`、原生 C11 **SaltyNX / Status Monitor** 浮层支持、`--onedir` `.zip` 安装器与 PE 元数据
- [x] **`v0.6.0 BETA`**：双栏调试/秘籍菜单重构 + NPC 生成与安全换肤（`RESTORE CJ`）、Walkman 模式（步行电台）+ 自定义音乐切歌与 `GetBeatInfo` 加固、原生掌机触屏导航 + 隐藏 PC 光标、修复 `ES2Shader::Select()` 渲染队列堆溢出、本地自备密钥 NRO 转 NSP 指南与旧二进制清理
- [x] **`v0.7.0 BETA`**：核心 2 非阻塞诊断日志 + 硬件/模拟器指纹 + `__libnx_exception_handler` 崩溃偏移、MIT `pl_mpeg` 开场视频播放（0 丢帧）、跳跳车 30.0 FPS 音轨头缓存 + `48000 Hz` OpenAL 包装 + 非阻塞电台切台 + 相机图库 142–153 ms 回读 + 休眠过滤、原生 `swkbd` PC 秘籍键盘 + 17 个载具秘籍 + `SPAWNER` 标签页（`46` 个验证 ID）及 `v0.7.0` 公开安装器（**Tako**、**Jetpack Downgrader**、防诈骗启动图）

</details>

---

## 🐛 问题反馈
提交崩溃、卡死或音频异常 Issue 时，请附上：
1. Switch 系统固件 / Atmosphere 版本、microSD 卡信息及频率配置（默认或超频）。
2. 清晰的复现步骤。
3. 来自 `sdmc:/switch/CarlNX/user/` 的 `carlnx.log`（如发生崩溃请一并提供 `carlnx.prev.log` 与 Atmosphère 崩溃报告），以及来自 `sdmc:/switch/CarlNX/` 的 `carlnx_install.log`。

---

## 🤝 社区、支持与致谢

欢迎 **Switch 实机测试者** 与 **C++ / Switch 自制程序开发者** 加入！提交 Pull Request 前请先阅读 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

- **配套 OTA 启动器（`GantonLauncher`）**：[https://github.com/Holymagi/GantonLauncher](https://github.com/Holymagi/GantonLauncher)
- **Discord** *（Ganton Project / NS3DX+ / CarlNX）*：[https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp 群组**：[https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **WhatsApp 频道**：[https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **自愿赞助（Tako）**：[https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — 支持 **印尼及国际** 支付方式（银行卡、QRIS、电子钱包）*（100% 自愿 — CarlNX 永远完全免费并开源）*

### 致谢名单
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — GTA: San Andreas PC v1.0 上游匹配 C++ 反编译项目
- **devkitPro / libnx** — Nintendo Switch 自制程序工具链
- **OpenAL Soft** — 音频播放后端
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — 用于启动视频播放的单头文件 MIT MPEG-1/MP2 解码器
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX 与 Status Monitor Overlay 协议
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch 按键提示图标（`CC0`）
- **dr_mp3 (mackron)** — 用于自定义音乐的单头文件 MP3 解码器
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — 安装器内推荐的开源补丁式 PC v1.0 降级工具（仅外部链接，未打包）
- **可选 PS2 视觉特效资源**（`timecyc.dat`、`SEABED.IPL`、`effects.fxp`、`effectsPC.txd`）— 还原 PS2 版的画面风格。`SEABED.IPL` 来自 **Kevin** 的 *PS2 Timecyc & Seabed*。如果您知道其他文件的分享者，欢迎提交 issue，我们会补充署名
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — 主开发者、Nintendo Switch 移植与维护
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — 联合开发者与 Beta 测试（GInput、通过 `Fura3DXPlus` 提供诊断日志参考、**`CarlNX-Mods`** ARM64 ASI Loader / CLEO5 / ModLoader 移植）
- **Beta 测试者与社区成员** — **Poro**、**Makiii**、**wwwwwe4331**、**Young Fellas**、**Rain (`rainftp`)**、**multifucctional**、**TwinFauza**、**StevensND**（SaltyNX 自制浮层参考）、**Maulana Alif Ramadhan**（在 CarlNX 上实测的印尼语 GXT 汉化/本地化 Mod），以及 Ganton Project / NS3DX+ / CarlNX 社区
- **Claude** — AI 贡献者（移植、架构、根因排查与代码协助）
- **Gemini** — AI 贡献者（调试、遥测日志分析、版本规划与文档编写）

---

## 📄 开源协议

- **CarlNX (Project Ganton)** Nintendo Switch 平台层（`port/linux/`）、构建脚本、BYOA 安装工具（`tools/installer/`）及文档：
  **版权所有 © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **上游引擎基础（`sa_modern`）**：
  基于 **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** 及其贡献者成果构建。

本仓库中的所有原创源代码与工具均按 **GNU 通用公共许可证 v3.0 或更高版本（`GPL-3.0-or-later`）** 开源发布 — 完整条款请参阅 [LICENSE](LICENSE) 文件。

本许可证**不涵盖**亦不授予以下内容的任何权利：
- **Grand Theft Auto: San Andreas**：所有原版游戏可执行文件、数据、音频与资源均归 Rockstar Games 及 Take-Two Interactive 所有。本仓库不含任何受版权保护的游戏文件或 ROM — **严格遵守 BYOA**。
- **第三方库、工具与资源**：位于 `thirdparty/` 和 `port/linux/movie/` 的第三方库（`zlib`、`libpng`、`libjpeg`、`dr_mp3`、`pl_mpeg` 等）、`devkitPro`/`libnx`、`OpenAL Soft`、**Kenney** Switch 按键图标（`CC0`）以及外部链接工具（如 **Jetpack Downgrader**）均保留各自原有许可协议。
