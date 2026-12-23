<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <b>🇨🇳 中文</b> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>《侠盗猎车手：圣安地列斯》（PC v1.0）的开源原生 Nintendo Switch（HorizonOS / ARM64）平台移植版</b><br>
  基于 C++98 / C11（<code>libnx</code>）、<code>OpenGL ES 3.2 (Mesa)</code> 和 <code>OpenAL Soft</code> 构建 — 源自 <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> 匹配反编译项目。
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
  <a href="#-下载与安装">下载与安装</a> •
  <a href="#-当前状态v070-beta">当前状态</a> •
  <a href="#-架构与源码编译">源码编译</a> •
  <a href="#-模组支持常见问题">模组 FAQ</a> •
  <a href="#-杀毒软件误报说明与-sha-256-校验值">SHA-256</a> •
  <a href="#-开发路线图">路线图</a> •
  <a href="#-社区支持与致谢">致谢</a> •
  <a href="#-许可证">许可证</a>
</p>

</div>

---

> [!WARNING]
> **免责声明、BYOA 与反盗版政策**
> - **100% 免费、非商业且开源（`GPL-3.0-or-later`）：** 请勿为 CarlNX 付费，也严禁将其放在付费墙或广告短链接后重新分发。
> - **严格 BYOA（自带游戏资源）：** 本仓库及 GitHub Releases 不托管任何受 Rockstar Games / Take-Two Interactive 版权保护的游戏资源、可执行文件、`.nsp` 安装包或 `prod.keys`。你必须自行提供合法获取的 **GTA: San Andreas PC v1.0** 文件。
> - **支持范围：** 仅对经过验证的纯净 PC v1.0 安装环境提供故障排查支持。盗版或深度修改的整合包属于 **DWYOR**（风险自负）。
> - *“NX”* 仅指 **Nintendo Switch**（任天堂主机的内部代号），与任何其他组织无关。

> [!IMPORTANT]
> **必须使用 Title Takeover 模式：** 启动任意已安装的 Switch 游戏时请一直按住 **`R`** 键进入 Homebrew Menu，以获取**完整内存访问权限（Full RAM）**。**不支持 Applet 模式（相册模式）。**

---

## ✨ 亮点功能（`v0.7.0 BETA`）

### `v0.7.0 BETA` 更新内容
- **诊断日志与崩溃报告重构：** 在核心 2 上运行非阻塞 64 KB 内存日志记录器（消除每 10 秒写入 SD 卡引起的卡顿），支持隐私安全的 Switch 硬件/模拟器指纹识别、启动配置/路径审计、完整的 `stderr`/OpenAL/GL/内存池错误捕获，以及带 `.nro` 相对 `addr2line` 偏移量与 32 条面包屑记录的 `__libnx_exception_handler` 崩溃转储。
- **开场动画视频恢复：** 集成轻量级 MIT 许可的 [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg)（`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`）MPEG-1/MP2 解码器，用于播放用户自备的 `movies/Logo.mpg` 和 `movies/GTAtitles.mpg`，保留原始宽高比黑边，支持 150 ms 防漂移按键跳过（忽略摇杆）、HOME 退出时的干净清理，以及文件缺失时的单行 BYOA 回退提示（已在 Switch V2 默认掌机频率下验证**零丢帧**）。
- **帧生成时间与音频优化：** Lowrider/节奏小游戏 SD 音轨头部缓存（10 个统计窗口内**锁定 `30.0 FPS`**，此前为 16–17 FPS；503,281 次调用仅需 91 次 SD 读取）、非阻塞电台切台（**`openal main=0 ms`**，此前卡顿 1.3–1.4 秒）、原生 Switch **`48000 Hz`** OpenAL SDL 输出包装、单次原地相机相册回读（`142–153 ms`，比此前 1.1 秒冻结快约 6.5 倍）、`rq_wait` 性能剖析（确认驾驶/传送期间着色器编译耗时 `0 ms`），以及休眠/唤醒时间差过滤（`>= 10 s` 记录为 `[Lifecycle] Suspended`）。
- **原生 PC 作弊码键盘与快捷载具生成器：** 使用 C11 `libnx` `swkbd` 输入官方 PC v1.0 作弊码（32 字符单行字母数字、250 ms 关闭后防抖、`TIMES_CHEATED` 反馈、输入文本绝不写入日志），完整修复全部 **17 个官方 PC 载具作弊码** + 喷气背包快捷方式（修复 Monster `556`、Hotring A/B `502`/`503`，以及通过 `CCheat::TankerCheat()` 生成的油罐车+拖车），并新增 **`SPAWNER`** 调试菜单标签页（涵盖摩托车含 BMX、热门汽车含 Patriot 及飞机/船只共 `46` 个已验证的 `ModelIds.h` ID）。
- **公开版 PC 图形安装器（`v0.7.0`）：** 更新 Windows `--onedir` `.zip`（`19.16 MiB`），新增 **Tako** 捐赠链接（支持印尼及国际银行卡、QRIS、电子钱包），将失效的旧版降级器链接替换为开源补丁式 [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)（支持正版 1.01、2.0 DVD、Steam、Rockstar Games Launcher），并更新 `splash_nvidia_qr.jpeg` 中的防骗提示。

### 成熟基础（源自 `v0.6.0 BETA` 及更早版本）
- **双栏调试、作弊与换肤菜单（`L3 + R3`）**，支持实时场景/皮肤预览、分类 `CCheat` 覆盖、**行人生成器与安全玩家换肤**（`RESTORE CJ`）以及 `settings.ini` 持久化保存。
- **步行收音机（“Walkman 模式”）与用户音轨加固：** 在 **`AUDIO`** 标签页中复用原生流（不额外占用 OpenAL 音源），支持载具切换保留（`RS_POLICE_BAND` 回退）、快速切歌保护，以及 `GetBeatInfo` 崩溃/锁帧修复。
- **原生掌机触屏导航**（`hidGetTouchScreenStates()`）：支持暂停/主菜单、暂停地图（拖动平移、双指捏合缩放、长按设标记点）、调试菜单与开场跳过；正常游玩和底座模式下严格忽略，并隐藏 PC 鼠标光标。
- **渲染队列、音频与遥测加固：** 修复 `ES2Shader::Select()` 堆越界问题（2,048 字节预留 + 动态扩容）、修复室内无声问题、2D 径向死区 + `MODERN`/`PS2 CLASSIC` 切换、原生 C11 **SaltyNX / Status Monitor** 遥测、HD 震动、**Kenney CC0** Switch 按键图标，以及本地自备密钥 NRO 转 NSP 快捷方式指南（[`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)）。

---

## 📊 当前状态（`v0.7.0 BETA`）

| 组件 | 状态 | 详情 |
| :--- | :---: | :--- |
| **启动与显示** | ✅ | 通过 Title Takeover 干净启动；自动适配**掌机 720p / 底座 1080p**；原生 RenderWare 启动画面 |
| **开场视频（`Logo.mpg` / `GTAtitles.mpg`）** | ✅ | 通过固定版本 MIT `pl_mpeg` 原生播放（Switch V2 默认频率零丢帧；缺失时走 BYOA 回退） |
| **游戏内 / 自由漫游与小游戏** | ✅ | 稳定的 `cdstream`（`pread` + 互斥锁）；渲染队列越界已修复；**58–60 FPS**（轻度超频）/ **平均 46–52 FPS**（默认）；Lowrider 锁定 **30.0 FPS**；相机相册 **142–153 ms** |
| **音频（音效、对话与电台）** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis**（使用 PC v1.0 `audio/`）；原生 **`48000 Hz`** 输出；非阻塞切台（`openal main=0 ms`），已修复室内静音卡顿 |
| **Walkman 模式（步行收音机）** | ✅ | 步行时复用原生电台流（调试菜单 `AUDIO` 页），室内环境音自动让位，上下车保留并写入 `settings.ini` |
| **用户音轨播放器** | ✅ | 支持 `user/User Tracks/` 中的 `.mp3`（`dr_mp3` + 跳转表）、`.ogg`、`.wav`；防快速切歌及 `GetBeatInfo` 修复 |
| **掌机触屏操作** | ✅ | 原生 C11 `libnx` 触屏，支持暂停/主菜单、地图（平移/缩放/标点）及调试菜单；隐藏 PC 光标；游玩与底座模式下禁用 |
| **调试、作弊、换肤与生成菜单** | ✅ | 按下 **`L3 + R3`** — 双栏覆盖菜单、原生 `swkbd` PC 作弊码输入、17 个载具作弊 + 喷气背包、**快捷生成器**（`46` 个 ID）、**行人生成与安全换肤**（`RESTORE CJ`） |
| **存档 / 读档与覆盖** | ✅ | 原子化 `sdmc:/` 存档 — 支持全部 **8 个 PC v1.0 存档槽**（`GTASAsf1..8.b`）及 `settings.ini`（100% 兼容 PC v1.0） |
| **操作、战斗与震动** | ✅ | 2D 径向死区、**`MODERN` / `PS2 CLASSIC`** 切换、校准模拟 `ZL`/`ZR`、HD 震动、Switch 图标及开镜武器支持 |
| **SaltyNX / Status Monitor** | ✅ | 直接从 `gta_sa.nro` 向 Status Monitor / Ultrahand 输出实时帧率与分辨率（`720p`/`1080p`）（需 SaltyNX ≥ 0.7.0） |
| **诊断日志与崩溃报告** | ✅ | 核心 2 非阻塞 64 KB 日志（`user/carlnx.log` / `carlnx.prev.log`）、硬件/模拟器指纹、休眠过滤及 `__libnx_exception_handler` `addr2line` 偏移量 |
| **PC 图形安装器（`v0.7.0`）** | ✅ | 双语 **EN / ID** Windows `--onedir` `.zip`（`19.16 MiB`），含 PE 元数据、PC v1.0 与 16 个音频流（`>= 2.4 GB`）校验、**Tako**、**Jetpack Downgrader** 及防骗 `loadscs.txd` 补丁 |
| **PS2 视觉效果** | ✅ | 可选纯资源包（`timecyc.dat`、`SEABED.IPL`、`effects.fxp`、`effectsPC.txd`）— 零帧率损耗 |
| **手动模组与 GXT 汉化/文本** | ✅ | 支持直接替换文件类模组（`gta3.img`、纹理、数据、`.gxt`） |
| **CLEO 与 ModLoader（`CarlNX-Mods`）** | 🧪 | 在独立配套仓库 **`CarlNX-Mods`** 中开发（ASI Loader `CarlNX-ASI.nro`、沙盒化 ARM64 `CLEO5` 及与 **FuraHan** 合作的 `ModLoader`）；保持原版 `gta_sa.nro` 纯净，自 `v0.8.0+` 起随正式版附带 `.symbols.txt` 符号文件 |

---

## 🚀 下载与安装

### 环境要求
- 运行 **Atmosphere CFW** 的 Nintendo Switch
- 正版 **GTA: San Andreas PC v1.0** 游戏文件（包含全部 16 个 `audio/streams` 文件，`>= 2.4 GB`）
  - *拥有正版 1.01、2.0 DVD、Steam 或 Rockstar Games Launcher 版？* 请使用开源补丁式 [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)（安装器内亦提供链接）。
- **推荐存储：** 格式化为 **FAT32** 的 **A2 级 microSD 卡**，以获得最佳随机读取速度与 HorizonOS 稳定性
- *（可选）* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand，用于实时帧率与分辨率遥测（直接由 `gta_sa.nro` 提供）
- 官方发布仅提供 **`.nro`**（与系统固件无关，无 keygen 锁定）。如需桌面快捷方式，请参考本地自备密钥指南 [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)。

### 方式一：PC 图形安装器（推荐 — Windows）
1. 从 [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) 下载 **`CarlNX_v0.7.0_BETA.zip`** 并解压。压缩包内同时包含 **`gta_sa.nro`** 和 **`CarlNX_Installer_v0.7.0_win64.zip`**。
   - 请同时解压 **`CarlNX_Installer_v0.7.0_win64.zip`**，并保持 `_internal/` 文件夹与 `CarlNX_Installer.exe` 在同一目录（不要单独移出 `.exe`）。
   - *从旧版本 CarlNX 升级？* 只需用新版 `gta_sa.nro` 直接覆盖 `sdmc:/switch/CarlNX/gta_sa.nro`，无需重新完整安装。
2. 运行 **`CarlNX_Installer.exe`**（支持实时 **EN / ID** 语言切换；若 `gta_sa.nro` 位于同级目录或 `switch/CarlNX/` 下将自动识别）。
3. 选择你的原始 **GTA: San Andreas PC v1.0** 文件夹以及 Switch SD 卡目标文件夹（`sdmc:/switch/CarlNX/`）。
   - *注意：* 安装器会自动为你 SD 卡上的 `models/txd/loadscs.txd` 打补丁，加入 CarlNX 启动水印、防骗提示及 1:1 社区二维码（不会修改你电脑上的原始文件）。
4. *（可选）* 勾选 **PS2 视觉效果** 和/或选择你的 **MP3 用户音轨** 文件夹。
5. 确保 `sdmc:/switch/CarlNX/gta_sa.nro` 就位，然后通过 **Title Takeover** 启动 **CarlNX**！

<details>
<summary><b>方式二：手动目录结构（点击展开）</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX 自制程序二进制文件
├── anim/                    # [必需] 来自 PC v1.0
├── audio/                   # [必需] 来自 PC v1.0 的 CONFIG、SFX、streams
├── data/                    # [必需] 来自 PC v1.0
├── models/                  # [必需] 来自 PC v1.0
├── movies/                  # [可选] 来自 PC v1.0 的 Logo.mpg 与 GTAtitles.mpg（原生 pl_mpeg 播放）
├── text/                    # [必需] 来自 PC v1.0（GXT 语言包放此处）
└── user/
    ├── User Tracks/         # 自定义 .mp3 / .ogg / .wav 音乐
    ├── alsoft.ini           # 自动生成的 OpenAL Soft 配置
    ├── settings.ini         # 自动生成（键位、死区、SaltyNX、Walkman、调试菜单）
    ├── carlnx.log           # 非阻塞运行诊断日志（轮转为 carlnx.prev.log）
    ├── carlnx_install.log   # 由 CarlNX 安装器生成
    └── GTASAsf1..8.b        # 存档槽位（兼容 PC v1.0）
```

</details>

### 快捷操作说明
- **`L3 + R3`**：打开 / 关闭双栏 **调试、作弊、换肤、Walkman（`AUDIO`）与快捷生成器（`SPAWNER`）菜单**
  - 在 **`PLAYER`** 中选择 **`Enter PC Cheat Code (Keyboard)`** 可调出 Switch 原生键盘（`swkbd`）输入官方 PC v1.0 作弊码
- **掌机触屏**：点击暂停/主菜单与滑块；在地图上拖动平移、双指捏合缩放、长按设标记点；在调试菜单内点击标签/条目并滑动滚动
- **Options → Controller Setup**：在 **`MODERN`** 与 **`PS2 CLASSIC`** 布局间切换，并调整 **`STICK DEADZONE`**（`10% / 14% / 18% / 22%`）
- **`ZL` / `ZR`**：瞄准 / 锁定（带三角 NPC 血量指示）与开火*（步行，含开镜武器）*；线性刹车/倒车与油门*（载具）*
- **`L` / `R` / `A`（载具）**：左看（`L`）、右看（`R`）、向后看（`L + R`）、手刹（`A`）

---

## 🏗️ 架构与源码编译

CarlNX 在保留上游桌面端兼容性的同时，将 Nintendo Switch（`#ifdef __SWITCH__`）代码隔离在清晰的平台层中：
- **引擎与游戏核心（`src/Game/`）：** 严格在 `-std=gnu++98` 下编译（与 `sa_modern` 保持一致），包含 `CarlNXDebugMenu`、`CarlNXWalkman` 与 `CarlNXTouch`。
- **HorizonOS C11 隔离层（`port/linux/platform/switch_boot.c`、`switch_saltynx.c`、`switch_diag.c`）：** 将 `libnx` 头文件、系统/硬件指纹查询、`__libnx_exception_handler` 崩溃转储、`swkbd` PC 作弊码键盘（`PortSwitchShowCheatKeyboard()`）、`SDL_OpenAudioDevice` `48000 Hz` 链接期包装、`HidVibrationDeviceHandle` HD 震动、`hidGetTouchScreenStates()` 触屏轮询及 SaltyNX IPC/共享内存遥测隔离在 `extern "C"` 钩子之后，避免 C++98/C11 ABI 冲突。
- **图形、流式加载、视频与音频（`port/linux/`）：** SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2（RWMBR，含加固的 uniform 队列预留与动态扩容）、`pread` + 互斥锁异步 `cdstream`、OpenAL Soft 1.21.1（`ALSOFT_CONF`）+ Vorbis + `dr_mp3` 用户音轨，以及固定版本 MIT `pl_mpeg`（`port/linux/movie/`）用于开场视频播放。
- **开源 BYOA 工具链（`tools/installer/`）：** 可交叉审计的 Python（`CustomTkinter` + `Pillow`）`--onedir` 安装器（`build_public.ps1`、`version_info.txt`、`v0.7.0`、Tako 与 Jetpack Downgrader 链接）及 RenderWare `.txd` 启动画面补丁工具（`carlnx_txd_patcher.py`）。

### 使用 devkitPro（`devkitA64`）交叉编译 `.nro`
安装 **devkitPro**（`switch-dev`、`switch-sdl2`、`switch-mesa`、`switch-openal`、`switch-libvorbis`、`switch-libpng`、`switch-libjpeg-turbo`、`switch-zlib`），然后在 devkitPro MSYS2 / Linux 终端中执行：

```bash
export PKG_CONFIG_LIBDIR=/opt/devkitpro/portlibs/switch/lib/pkgconfig

cmake -G "Unix Makefiles" -S port/linux -B build/switch   -DCMAKE_BUILD_TYPE=Release   -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake   -DGTASA_PORT_ARCH=aarch64   -DGTASA_PORT_VULKAN=off   -DGTASA_PORT_MOVIES=plmpeg   -DGTASA_PORT_AUDIO=openal   -DGTASA_PORT_USERTRACKS=drmp3   -DCARLNX_BETA_BUILD=ON   -DGTASA_NRO_VERSION=0.7.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

输出文件：`build/switch/gta_sa.nro`。代码风格、分支流程及 PR 规范请参阅 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

---

## 🧩 模组支持常见问题
- **手动替换文件类模组能用吗？**
  **可以。** 替换 `models/gta3.img` 中的人物/载具模型、贴图修改、数据调整以及自定义 `.gxt` 语言包，只需在复制到 Switch 前直接应用到你的 PC v1.0 文件中即可。*（重度模组属于 DWYOR，帧率通常在 38–45 FPS 左右。）*
- **是否支持 CLEO 和 ModLoader（`.asi`）？**
  **正在独立配套仓库（`CarlNX-Mods`）中积极测试。** 标准 Windows x86 `.asi` 插件无法直接在 Switch 上运行，因此我们正与 **FuraHan** 合作开发原生 ARM64 版本的 **Ultimate ASI Loader**（`CarlNX-ASI.nro`）、**CLEO5**（沙盒限制在 CarlNX 目录内）以及 **ModLoader**，作为可选独立启动器发布。这使原版 `gta_sa.nro` 保持完全纯净；自 `v0.8.0+` 起，官方发布将附带匹配的 `gta_sa.elf.symbols.txt` 供 `CarlNX-Mods` 使用，并在 `v0.8.1` 中逐步推出可选的安装器集成。

---

## 🛡️ 杀毒软件误报说明与 SHA-256 校验值

> [!NOTE]
> **`CarlNX_Installer` 误报说明：** 自 `v0.5.0` 起，Windows 安装器使用 **PyInstaller `--onedir --noupx`** 打包于纯净的 `.zip` 压缩包中，并填充了完整的 PE `FileVersionInfo` 元数据与精简原生模块。由于这是未购买付费代码签名证书的开源构建，VirusTotal 上个别激进的启发式引擎仍可能标记 `CarlNX_Installer.exe`（早期 `v0.5.0` 构建在 **SentinelOne Static ML** 及 `BitDefender`、`CrowdStrike`、`Avast`、`AVG`、`Windows Defender`、`ClamAV` 等主流杀软中均报告为**未检出 / Undetected**）。
> 你随时可以直接查看或运行开源 Python 源码：[`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) 与 [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py)。

| 文件（`v0.7.0 BETA`） | 大小 | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.7.0_BETA.zip` *（整合包）* | — | `a14f4d2809394383b99f16e000d314c50d87eaf81ae27063e2f683f519a22d78` |
| `CarlNX_Installer_v0.7.0_win64.zip` *（包内）* | `19.16 MiB` | `197cca5e22a486271a4da8b368c6045613cf1d3d7a8af987abb39b34be9d6604` |
| `CarlNX_Installer.exe` *（安装器 ZIP 内）* | `3.33 MB` | `2b0adefa85116c158b04c81cedb73e2d2363edac9e29676e06403526988734cf` |
| `gta_sa.nro` *（包内）* | `12.69 MiB` | `906b89bea579de592746ad36ee73f239b4ead4a9baa665d72e130d2f676a779f` |

---

## 🐞 已知问题
- 在圣菲耶罗（San Fierro）高速驾驶时偶尔会出现短暂卡顿，原因在于 Mesa/nouveau 上的纹理上传（`textures=`）（`v0.7.0` 的 `rq thread:` 剖析已确认着色器编译耗时为 `0 ms/0`）— 纹理上传节流计划在 `v0.8.0` 中优化。
- 后台线程首缓冲区音频存在轻微延迟，且过场动画/休眠恢复后偶发 `draws=` 峰值，将在 `v0.8.x` 稳定化周期中持续监控。

---

## 🛠️ 开发路线图

### 进行中与计划中
- **`v0.8.0 BETA`（按键重映射、体感瞄准与原版功能冻结）**
  - [x] **自定义按键映射**：分模式步行与载具重映射，保存至 `settings.ini` 并支持动态 Switch 提示图标
  - [x] **可选陀螺仪体感瞄准**：C11 `libnx` 六轴传感器瞄准（`HidSixAxisSensorState`，默认关闭），支持自由瞄准与开镜武器
  - [x] **核心打磨与 GLES 上传缓冲池**：真机验证 58–60 FPS 帧节奏、节拍头缓存及供 `CarlNX-Mods` 使用的 `gta_sa.elf.symbols.txt` 制品
  - [ ] **最终发布同步**：在 GitHub Releases 上同步公开源码/标签并附加符号包
- **`v0.8.1 BETA`（社区功能、模组安装器集成与体验优化）**
  - [ ] **任务选择器**：直接从调试菜单跳转到主线剧情任务
  - [ ] **过场/剧情角色皮肤**：在安全换肤器中扩展专属剧情与过场角色模型（不止普通行人皮肤）
  - [ ] **可选 `CarlNX-Mods` 安装器集成**：在 PC 图形安装器中推出可选的 ASI Loader + 沙盒化 CLEO5 + ModLoader 支持（配合已验证的 `.symbols.txt` 校验）
  - [ ] **诊断与社区热修复**：5 文件日志轮转、减少误报缺失文件警告、文档清理及 `v0.8.0` 后修复
- **`v0.8.2 BETA`（前端优化与安全退出加固）**
  - [ ] **前端与设置打磨**：基于 C++98 安全规范迭代菜单与显示配置
  - [ ] **音频线程退出加固**：经真机验证的退出时音频线程干净销毁
  - [ ] **核心稳定性修复**：持续改进内存与流式加载可靠性
- **`v0.9.0 RC`（候选发布版 1 — 1.0 前功能冻结）**
  - [ ] **1.0 前功能冻结**：定稿前端/设置细节并在 `v1.0.0` 前锁定核心行为
  - [ ] **端到端主线与小游戏 QA 全面测试**：在 Switch V1/V2/Lite（默认与超频）上全面验证电台/Walkman、体感与 100% PC v1.0 存档兼容性
  - [ ] **模组生态 ABI 稳定化**：冻结 `CarlNX-Mods`（`CarlNX-ASI.nro`、CLEO5、ModLoader）符号与头文件基线
- **`v0.9.1 RC`（候选发布版 2 — 正式版前最后打磨）**
  - [ ] **RC 回归与边界问题修复**：解决 `v0.9.0 RC` 真机压力测试中发现的最后问题
  - [ ] **安装器与发布包最终校验**：晋升正式版前对原版及可选 `CarlNX-Mods` 包进行端到端验证
- **`v1.0.0 Stable`（首个正式稳定版与配套模组生态）**
  - [ ] **稳定的原版 `gta_sa.nro` 基线**：达到生产级标准的原生 Switch 移植版，100% 兼容 PC v1.0 存档
  - [ ] **官方 `CarlNX-Mods` 配套发布**：与 **FuraHan** 合作推出沙盒化原生 ARM64 **CLEO5**、**ModLoader** 与 **Ultimate ASI Loader**（`CarlNX-ASI.nro`）
- **`v1.0.1`（CJK / 多语言支持）**
  - [ ] `CText` 中的 UTF-8/GBK 支持 + 动态 TTF 字体图集（`stb_truetype` / FreeType）
- **`v1.2.0`（PS2 菜单风格）**
  - [ ] 选择性向后移植 C++98 安全的 **PlayStation 2 菜单风格** + 显示设置布局（带安全 GXT 回退）
- **长期研究**
  - [ ] 评估向 **`deko3d`** 图形后端迁移、用户音轨 **Opus** 编解码器支持及扩展 `CarlNX-Mods` 工具链

<details>
<summary><b>已完成版本（v0.2.0 – v0.7.0 BETA）</b></summary>

- [x] **`v0.2.0 BETA`**：修复新游戏崩溃、真机 Switch 启动、原子化 8 槽 `sdmc:/` 存档、OpenAL Soft + Vorbis 音频、`dr_mp3` 用户音轨、手柄锁定 + Kenney Switch 图标、`carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**：原生 `libnx` HD 震动、稳定 `cdstream`（`pread` + 互斥锁）基线、修复 `CAETrackLoader` 双重释放、干净退出至 `hbmenu` / HOME 菜单
- [x] **`v0.4.0 BETA`**：双语（**EN / ID**）Windows 图形安装器、可选纯资源 **PS2 视觉效果**、双栏**调试与作弊菜单**（`L3 + R3`）、三角 NPC 锁定血量指示、已验证的 GXT 本地化支持、8 小时以上压测稳定
- [x] **`v0.4.1 BETA`**：修复调试菜单输入穿透、拆分载具 `R`/`A` 键位并支持自动迁移、修复理发店/改车厂/下注提示、支持开镜武器射击（`ZL` + `ZR`）及快速开火音效修复、统一 `0.4.1` 版本号与 `carlnx.prev.log` 轮转、通过 BYOA TXD 补丁器实现原生 RenderWare 启动水印与清晰 1:1 社区二维码，以及 `--noupx` 安装器误报修复
- [x] **`v0.5.0 BETA`**：修复 ~2.8 秒室内静音卡顿与电台名称日志、`alsoft.ini` OpenAL 配置、`dr_mp3` 跳转表、2D 径向死区与 `MODERN`/`PS2 CLASSIC` 切换、校准模拟 `ZL`/`ZR`、原生 C11 **SaltyNX / Status Monitor** 覆盖支持，以及带 PE 元数据与精简载荷的 `--onedir` `.zip` 安装器
- [x] **`v0.6.0 BETA`**：双栏调试/作弊菜单重构 + 行人生成与安全换肤（`RESTORE CJ`）、Walkman 模式（步行收音机）+ 用户音轨跳过与 `GetBeatInfo` 加固、原生掌机触屏导航 + 隐藏 PC 光标、修复 `ES2Shader::Select()` 渲染队列堆越界、本地自备密钥 NRO 转 NSP 指南与旧二进制清理
- [x] **`v0.7.0 BETA`**：核心 2 非阻塞诊断日志 + 硬件/模拟器指纹 + `__libnx_exception_handler` 崩溃偏移量、固定版本 MIT `pl_mpeg` 开场视频播放（零丢帧）、Lowrider 30.0 FPS 节拍头缓存 + `48000 Hz` OpenAL 包装 + 非阻塞电台切台 + 相机相册 142–153 ms 回读 + 休眠过滤、原生 `swkbd` PC 作弊码输入 + 17 个载具作弊 + `SPAWNER` 标签页（`46` 个 ID），以及 `v0.7.0` 公开安装器（**Tako**、**Jetpack Downgrader**、防骗启动画面）

</details>

---

## 🐛 错误报告
提交崩溃、卡死或音频问题的 Issue 时，请附带：
1. Switch 系统固件 / Atmosphere 版本、microSD 卡信息及频率配置（默认或超频）。
2. 清晰的复现步骤。
3. 位于 `sdmc:/switch/CarlNX/user/` 下的 `carlnx.log`（若发生崩溃，请同时附上 `carlnx.prev.log` 与 Atmosphère 崩溃报告）及 `carlnx_install.log`。

---

## 🤝 社区、支持与致谢

欢迎**真机 Beta 测试者**和 **C++ / Switch 自制程序开发者**加入！提交 Pull Request 前请先阅读 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

- **Discord** *（NS3DX+ / CarlNX）*：[https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp 群组**：[https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **WhatsApp 频道**：[https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **可选捐赠（Tako）**：[https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — 支持**印尼及国际**支付方式（银行卡、QRIS、电子钱包）*（100% 自愿 — CarlNX 将始终完全免费且开源）*

### 致谢
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — 上游 GTA: San Andreas PC v1.0 匹配 C++ 反编译项目
- **devkitPro / libnx** — Nintendo Switch 自制程序开发工具链
- **OpenAL Soft** — 音频播放后端
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg)（Dominic Szablewski）** — 用于开场视频的单头文件 MIT MPEG-1/MP2 解码器
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX 与 Status Monitor Overlay 协议
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch 按键提示图标（`CC0`）
- **dr_mp3（mackron）** — 用于用户音轨的单头文件 MP3 解码器
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — 安装器内推荐的开源补丁式 PC v1.0 降级工具（外部链接，未内置）
- **可选 PS2 视觉效果资源**（`timecyc.dat`、`SEABED.IPL`、`effects.fxp`、`effectsPC.txd`）— *[TODO: 请补充可选资源包中 4 个原版模组的准确名称、作者及来源链接]*
- **Kishishako Magi / Holymagi（MoeDev / Project Ganton）** — 主开发者、Nintendo Switch 移植与维护
- **[FuraHan](https://github.com/FuraHan)（NS3DX+）** — 联合开发者与 Beta 测试（GInput、`Fura3DXPlus` 诊断日志参考、**`CarlNX-Mods`** ARM64 ASI Loader / CLEO5 / ModLoader 移植）
- **Beta 测试者与社区** — **Poro**、**Makiii**、**wwwwwe4331**、**Young Fellas**、**multifucctional**、**TwinFauza**、**StevensND**（SaltyNX 自制覆盖层参考）、**Maulana Alif Ramadhan**（在 CarlNX 上测试的印尼语 GXT 模组），以及 NS3DX+ / CarlNX 社区
- **Claude** — AI 贡献者（移植、架构、根因调试与代码协助）
- **Gemini** — AI 贡献者（调试、遥测日志分析、发布规划与文档编写）

---

## 📄 许可证

- **CarlNX（Project Ganton）** Nintendo Switch 平台层（`port/linux/`）、构建脚本、BYOA 安装器工具（`tools/installer/`）及文档：
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **上游引擎基础（`sa_modern`）**：
  基于 **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** 及其贡献者构建。

本仓库中的所有原创源代码和工具均为自由软件，依据 **GNU 通用公共许可证 v3.0 或更高版本（`GPL-3.0-or-later`）** 许可 — 完整文本请参阅 [LICENSE](LICENSE) 文件。

本许可证**不**涵盖且不授予以下内容的任何权利：
- **Grand Theft Auto: San Andreas**：所有原始游戏可执行文件、数据、音频与资源均归 Rockstar Games 和 Take-Two Interactive 所有。本仓库不包含任何受版权保护的游戏文件或 ROM — **严格 BYOA**。
- **第三方库、工具与资源**：`thirdparty/` 及 `port/linux/movie/` 中的库（`zlib`、`libpng`、`libjpeg`、`dr_mp3`、`pl_mpeg` 等）、`devkitPro`/`libnx`、`OpenAL Soft`、**Kenney** Switch 按键图标（`CC0`）以及外部链接的工具（如 **Jetpack Downgrader**）仍受各自原有许可证约束。
