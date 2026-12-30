<div align="center">

<h1>如何提取并准备适用于 CarlNX 的 GTA: San Andreas PC v1.0 文件</h1>

<p>
  <a href="readme-dump.md">🇬🇧 English</a> • <a href="readme-dump_ID.md">🇮🇩 Bahasa Indonesia</a> • <b>🇨🇳 中文</b> • <a href="readme-dump_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>适合新手的完整图文流程指南（支持实体 DVD/CD 光盘版、Steam 版与 Rockstar Games Launcher 版）</b><br>
  严格遵循 BYOA（自备正版游戏资源）原则 — 手把手教你从正版 PC 游戏准备干净的 Switch 专用文件。
</p>

<p>
  <a href="README_ZH.md">
    <img src="https://img.shields.io/badge/%E2%86%90%20%E8%BF%94%E5%9B%9E-%E4%B8%BB%20README-blue?style=for-the-badge&logo=github" alt="返回主 README">
  </a>
  <a href="https://github.com/Zalexanninev15/Jetpack-Downgrader/releases">
    <img src="https://img.shields.io/badge/%E5%B7%A5%E5%85%B7-Jetpack%20Downgrader-2EA44F?style=for-the-badge&logo=github" alt="Jetpack Downgrader">
  </a>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">
    <img src="https://img.shields.io/badge/%E5%8F%91%E5%B8%83-CarlNX%20v0.9.1%20BETA-brightgreen?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="CarlNX v0.9.1 BETA">
  </a>
</p>

</div>

---

> [!WARNING]
> **版权声明与反盗版政策（Strictly BYOA）**
> - CarlNX **不包含**也不提供任何受版权保护的游戏文件、破解主程序或盗版资源链接。
> - 请务必使用你**合法购买并拥有的经典版 Grand Theft Auto: San Andreas（PC）**。
> - 本指南仅说明如何定位、备份副本并将自己的正版 PC 文件降级为干净的 **PC v1.0**，以便在 Nintendo Switch 上运行 CarlNX。

---

## 📋 快速检查：你拥有哪个版本？

开始前，请先确认你的 GTA: San Andreas 版本：

| 游戏版本 | 是否需要降级？ | 推荐操作 |
| :--- | :---: | :--- |
| **经典实体 DVD / CD 版（v1.0）** | ❌ **否** | 直接复制游戏文件夹 → 使用 CarlNX 安装器 |
| **经典实体 DVD / CD 版（v1.01 或 v2.0）** | ✅ **是** | 复制副本 → 使用 **Jetpack Downgrader** 降级 |
| **Steam（经典版）** | ✅ **是** | 复制副本 → 使用 **Jetpack Downgrader** 降级 |
| **Rockstar Games Launcher（经典版）** | ✅ **是** | 复制副本 → 使用 **Jetpack Downgrader** 降级 |
| **最终版 / The Definitive Edition（虚幻引擎）** | 🚫 **不支持** | 无法用于 CarlNX |
| **Android / iOS / PS2 / Xbox 版** | 🚫 **不支持** | 仅支持经典 **PC v1.0** 文件 |

> [!TIP]
> **快速区分 Steam/RGL 版与光盘版的小技巧：**
> - **Steam / Rockstar Games Launcher：** 主程序通常叫 **`gta-sa.exe`**（带**连字符 `-`**）。
> - **实体光盘 v1.0 / v1.01 / v2.0：** 主程序通常叫 **`gta_sa.exe`**（带**下划线 `_`**）。

---

## 🧰 准备工作

1. **Windows 电脑**（Windows 7 或更高版本）。
   - *Jetpack Downgrader 需要 **.NET Framework 4.8**（现代 Windows 10/11 通常已自带）。*
   - *Linux / macOS 用户：可在 Windows 虚拟机或 Wine/CrossOver 中降级，或临时借用 Windows 电脑操作一次。*
2. 至少 **~10 GB 临时可用硬盘空间**（用于制作独立工作副本，不破坏原版安装）。
3. 已安装的合法经典版 **GTA: San Andreas（PC）**。
4. *（如需降级）* [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) — 基于补丁的开源降级工具（MIT 协议，仅支持正版游戏）。
5. Switch 用的 **microSD 存储卡**（推荐使用 **A2 级别**并格式化为 **FAT32**，以获得更快的加载速度与稳定性）及读卡器。

---

## 第一步：找到游戏安装文件夹

根据你的版本选择对应步骤：

### 选项 A — 实体 DVD / CD 版（v1.0、v1.01 或 v2.0）
1. 使用正版光盘正常安装游戏。
2. 右键点击桌面（或开始菜单）上的 **GTA: San Andreas** 快捷方式 → 点击 **打开文件所在的位置**。
   - *提示：若开始菜单只打开了快捷方式文件夹，请再右键该快捷方式点击一次 **打开文件所在的位置**。*
3. 你应能看到 `anim`、`audio`、`data`、`models`、`movies` 和 `text` 等文件夹。

### 选项 B — Steam（经典版）
1. 打开 **Steam** → 进入 **库（Library）**。
2. 右键点击 **Grand Theft Auto: San Andreas** → **管理** → **浏览本地文件**。
   - *（或：右键 → **属性** → **已安装文件** → **浏览**。）*
3. 默认 64 位 Windows 路径通常为：
   ```text
   C:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto San Andreas\
   ```

### 选项 C — Rockstar Games Launcher（RGL / RGS）
1. 打开 **Rockstar Games Launcher** → 点击右上角 **设置（Settings）**。
2. 在 **我的已安装游戏（My installed games）** 下选择 **Grand Theft Auto: San Andreas**。
3. 在 **查看安装文件夹（View installation folder）** 旁点击 **打开（Open）**。
   - 默认路径通常位于：
     ```text
     C:\Program Files\Rockstar Games\Grand Theft Auto San Andreas\
     ```
     *（如安装了默认 Games 库目录，则可能在 `C:\Program Files\Rockstar Games\Games\` 下。）*

---

## 第二步：复制一份独立的工作副本（切勿跳过！）

> [!IMPORTANT]
> **切勿直接在 Steam 或 Rockstar Games Launcher 的原版目录中运行降级工具！**
> 先复制一份副本可以避免损坏原版游戏，也能防止平台自动更新或校验文件时覆盖你的 v1.0 文件。

1. 在 `Program Files` 之外新建一个简单目录，例如：
   ```text
   C:\GTA_SA_Dump\
   ```
   *（放在 `C:\Program Files` 之外可以避免 Windows 权限写入报错。）*
2. 回到第一步打开的游戏文件夹，按 **`Ctrl + A`** 全选，再按 **`Ctrl + C`** 复制。
3. 打开 `C:\GTA_SA_Dump\`，按 **`Ctrl + V`** 粘贴。
4. 等待复制完全结束（完整经典 PC 版通常超过 `3.5 GB`）。

接下来**只操作 `C:\GTA_SA_Dump\`**，保持原版文件夹原封不动！

---

## 第三步：降级到 PC v1.0（光盘原版 v1.0 可直接跳过）

如果你的光盘版本**已经是干净的 v1.0**，可直接跳到**第四步**。

如果你使用 **Steam**、**Rockstar Games Launcher**、**光盘 v2.0** 或 **光盘 v1.01**：

1. 前往官方 GitHub 下载最新版的 **Jetpack Downgrader**：
   - [**Zalexanninev15/Jetpack-Downgrader Releases**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)
2. 将压缩包解压到单独文件夹（例如 `C:\JetpackDowngrader\`），然后运行 **`app.exe`**。
   - *可选：* 可通过界面语言图标切换界面语言（目前支持英语/俄语）。
3. **Stage 1（选择游戏目录）：**
   - 进入 Stage 1（或按 `Ctrl + O`），选择你的**工作副本**：**`C:\GTA_SA_Dump\`**（不要选原版 Steam/RGL 目录！）。
   - 保持默认推荐选项勾选即可。
4. **Stage 2（Mod 选项）— 请全部留空！**
   - **不要勾选任何额外 Mod**，以确保导出的文件是 **100% 纯净原版 PC v1.0**，避免在 CarlNX 上出现兼容问题。
5. **Stage 3（下载补丁并降级）：**
   - 进入 Stage 3（或按 `Ctrl + S`）。
   - 若尚未下载补丁，先点击 **Download patches** 等待下载完成。
   - 然后点击 **Downgrade**！
6. 控制台窗口会显示进度。等待处理完成且无报错，看到成功提示即可。
   - *提示：若报错，请检查 `C:\GTA_SA_Dump\` 是否不在 `Program Files` 内、此前是否未打过 Mod，也可按 `F12` 后重试。*

---

## 第四步：检查 PC v1.0 文件是否完整

在复制到 Switch microSD 卡之前，请检查 `C:\GTA_SA_Dump\` 中的以下文件夹：

| 文件夹 / 文件 | 是否必需 | 说明 |
| :--- | :---: | :--- |
| `anim/` | **必需** | 角色与游戏动作动画 |
| `audio/` | **必需** | 包含 `CONFIG/`、`SFX/` 和 `streams/` |
| `data/` | **必需** | 游戏数据表、地图、`script/main.scm`、`script/SCRIPT.IMG` |
| `models/` | **必需** | `gta3.img`、`gta_int.img`、`cutscene.img`、`player.img`、`coll/`、`txd/` |
| `text/` | **必需** | 字幕与菜单文本（如 `american.gxt`） |
| `movies/` | *可选* | `Logo.mpg` 和 `GTAtitles.mpg`（原生 `pl_mpeg` 播放，可省略） |

### 检查 `audio/streams/` 中的全部 16 个文件
打开 `C:\GTA_SA_Dump\audio\streams\`，确认以下 **16 个文件**全部存在（缺失会导致电台无声或无法通过安装器检查）：

```text
AA   ADVERTS   AMBIENCE   BEATS   CH   CO   CR   CUTSCENE
DS   HC        MH         MR      NJ   RE   RG   TK
```

> [!NOTE]
> - 安装器要求仅 **`audio`** 文件夹就达到 **`>= 2.4 GB`**。如果更小，通常是音频不完整的 RIP 版本。
> - **不需要把 `gta_sa.exe` 复制到 Switch 的 microSD 卡** — CarlNX 使用原生 ARM64 程序 `gta_sa.nro` 运行。`gta_sa.exe` 只需留在电脑的 `C:\GTA_SA_Dump\` 供安装器校验版本即可。

---

## 第五步：复制文件到 Nintendo Switch 的 microSD 卡

使用读卡器将 Switch 的 microSD 卡连接到电脑（速度更快且更稳妥），然后二选一：

### 方法 A：PC 图形安装器（最推荐新手）
1. 从 [`v0.8.1` 发布页](https://github.com/Holymagi/CarlNX/releases) 下载 **`CarlNX_v0.8.1_BETA.zip`**，并解压 **`CarlNX_Installer_v0.8.1_win64.zip`**（*保持 `_internal/` 与 `CarlNX_Installer.exe` 在同一目录*）。
2. 运行 **`CarlNX_Installer.exe`**（支持界面即时切换 **EN / ID**）。
3. 源目录选择 **`C:\GTA_SA_Dump\`**，目标目录选择 microSD 卡上的 **`sdmc:/switch/CarlNX/`**。
   - *提示：安装器会自动校验 PC v1.0 与全部 16 个 `audio/streams` 文件，且不会改动你的 PC 文件。*
4. 安装完成后，从 [**CarlNX `v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) 下载最新的 **`gta_sa.nro`**，覆盖到 `sdmc:/switch/CarlNX/gta_sa.nro`。

### 方法 B：手动复制
从 `C:\GTA_SA_Dump\` 将以下文件夹直接复制到 `sdmc:/switch/CarlNX/`：
- `anim/`
- `audio/`
- `data/`
- `models/`
- `text/`
- `movies/` *（可选）*

然后将[最新版 CarlNX](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) 的 **`gta_sa.nro`** 放入 `sdmc:/switch/CarlNX/`。

最终 microSD 目录结构如下：

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro
├── anim/
├── audio/
├── data/
├── models/
├── movies/       (可选)
└── text/
```

---

## 第六步：在 Switch 上正确启动 CarlNX

1. 安全弹出 microSD 卡并插回 Nintendo Switch。
2. 启动 **Atmosphère CFW**。
3. **按住 `R` 键**启动任意已安装的游戏，以 **Title Takeover（完整内存模式 / Full RAM）** 打开 Homebrew Menu。
   - ⚠️ **切勿从相册（Applet Mode）启动 CarlNX** — 内存不足且不受支持。
4. 启动 **CarlNX**，等待开机自检界面（Boot Check）检查文件。
   - 所有必需文件应显示白色 **`OK`**！
5. *（可选）* 确认游戏在 Switch 上运行正常后，可删除电脑上临时的 `C:\GTA_SA_Dump\`，也可以保留作为纯净备份方便今后更新或安装 Mod。

---

## ❓ 新手常见问题（FAQ）

- **为什么游戏文件夹里有 *Unreal Engine* 或 `Gameface` 目录？**
  你安装的是 **GTA: San Andreas – The Definitive Edition（最终版）**。CarlNX 仅支持**经典版 PC**（非虚幻引擎版）。
- **开机出现黄色警告框（`CAUTION : BOOT ERROR 01`）并伴随 `1710 Hz` 蜂鸣声！**
  说明有必需文件显示红色 **`MISSING`**（例如 `MODELS/GTA3.IMG`）。请从 `C:\GTA_SA_Dump\` 重新复制缺失文件到 `sdmc:/switch/CarlNX/`，并确认复制过程没有中断。
- **降级后 Steam 或 Rockstar Games Launcher 报错怎么办？**
  这是因为你直接降级了原版目录而不是副本。在 Steam / RGL 中使用 **验证游戏文件完整性** 即可恢复原版，然后先复制到 `C:\GTA_SA_Dump\` 再重新降级。
- **Jetpack Downgrader 无法打开或提示权限错误。**
  请确认已安装 **.NET Framework 4.8**，工具来自 [GitHub 官方页面](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)，且 `C:\GTA_SA_Dump\` **不在** `C:\Program Files` 内。
- **电台音乐或过场语音没有声音。**
  请检查 `sdmc:/switch/CarlNX/audio/streams/` 是否完整包含全部 16 个文件（`AA` 至 `TK`）。
- **刚启动就闪退或提示内存不足。**
  请务必按住 **`R`** 启动已安装游戏进入 **Title Takeover**，不要通过相册（Applet Mode）启动。
- **仍需帮助？**
  请前往 [CarlNX Discord](https://discord.gg/zmZqHVWUhZ) 并附上 `sdmc:/switch/CarlNX/user/carlnx.log`（如使用安装器也附上 `carlnx_install.log`）。仅针对合法且干净的 PC v1.0 文件提供故障排查支持。

---

<div align="center">
  <a href="README_ZH.md">← 返回主 README</a> •
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">下载 CarlNX v0.9.1 BETA</a> •
  <a href="https://discord.gg/zmZqHVWUhZ">Discord 社区支持</a>
</div>
