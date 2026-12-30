<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b> • <a href="README_ZH.md">🇨🇳 中文</a> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>Port Native Open-Source Grand Theft Auto: San Andreas (PC v1.0) untuk Nintendo Switch (HorizonOS / ARM64)</b><br>
  Dibangun menggunakan C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, dan <code>OpenAL Soft</code> — berbasis dekompilasi <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">
    <img src="https://img.shields.io/badge/Rilis-v0.9.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.9.1 BETA">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/OTA%20Updater-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
  </a>
  <a href="readme-dump_ID.md">
    <img src="https://img.shields.io/badge/Panduan-Dump%20GTA%20SA%20PC%20v1.0-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white" alt="Cara Dump GTA SA PC v1.0">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/Lisensi-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Kebijakan-100%25%20Gratis%20%7C%20BYOA-blue?style=for-the-badge" alt="Gratis & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Gabung%20Komunitas-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Dukungan-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Dukung di Tako">
  </a>
</p>

<p>
  <a href="readme-dump_ID.md">Cara Dump</a> •
  <a href="#-unduh--instalasi">Unduh & Instalasi</a> •
  <a href="#-status-saat-ini-v091-beta">Status</a> •
  <a href="#%EF%B8%8F-arsitektur--kompilasi-dari-source">Build Source</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#%EF%B8%8F-catatan-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#%EF%B8%8F-roadmap">Roadmap</a> •
  <a href="#-komunitas-dukungan--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Disclaimer, Kebijakan BYOA & Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk CarlNX atau menyebarkannya di balik paywall/shortlink.
> - **Strictly BYOA (Bring Your Own Assets):** Nol file data game berhak cipta milik Rockstar Games / Take-Two Interactive, executable game, paket `.nsp`, atau `prod.keys` yang disertakan dalam repositori ini maupun rilis `v0.9.1 BETA`. Anda wajib menyediakan file **GTA: San Andreas PC v1.0** legal milik sendiri.
> - **Batas Dukungan:** Bantuan troubleshooting hanya diberikan untuk instalasi PC v1.0 bersih yang terverifikasi. Salinan bajakan atau mod berat adalah **DWYOR** (Do With Your Own Risk).
> - *"NX"* merujuk khusus pada **Nintendo Switch** (kode nama konsol Nintendo) dan tidak berafiliasi dengan grup lain mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover:** Selalu tahan **`R`** saat membuka game Switch terpasang untuk masuk ke Homebrew Menu dengan **akses Full RAM**. **Applet Mode (Album) TIDAK didukung.**

---

## ✨ Sorotan Utama (`v0.9.1 BETA`)

### Yang Baru di `v0.9.1 BETA`
- **Permainan Lebih Mulus:** 85 shader umum kini disiapkan di balik layar loading, bukan di tengah permainan. Shader lain yang Anda temui akan diingat untuk start berikutnya (`user/carlnx_shaders.txt`). Tekstur kecil disiapkan lebih awal, dan kunci 30 FPS tidak lagi melonjak di atas 30 setelah patah-patah.
- **Upscaler Eksperimental (default OFF):** `Debug Menu → SETTINGS → Upscaler / Sharpening` menyediakan **SGSR v1** dan **FSR 1.0** (adegan 3D digambar di 67%, lalu diperbesar) serta **AMD CAS** (hanya penajaman). HUD, menu, dan teks selalu di resolusi penuh. Dalam satu kali benchmark di Switch V2 (handheld, game di 1080p, overclock), SGSR v1 menaikkan Gant Bridge dari `42,7` ke `60,0 FPS`; lokasi yang dibatasi CPU naik lebih sedikit.
- **Boot Check ala Mesin Arcade:** Menampilkan konsol, firmware, file game, dan output suara di setiap start. Lanjut otomatis setelah 10 detik, atau tekan `A` / `+` untuk melewati. `L3 + R3` membuka tes suara. Jika ada file game yang hilang, layar peringatan menampilkan daftarnya disertai bunyi beep.
- **Laporan Benchmark Lebih Lengkap:** Waktu per frame untuk game, render thread, dan GPU, apa yang membatasi frame rate, penyebab tiap jeda panjang, dan upscaler yang dipakai.

### Dari `v0.9.0 RC`
- **UI Controller Setup & Auto-Detect:** Diagram visual kontroler untuk **Joy-Con (Handheld / Dual)** dan **Pro Controller** dengan penanda tombol dinamis untuk preset **`MODERN`** dan **`PS2 CLASSIC`**. Deteksi **`AUTO`** otomatis mengubah diagram dan label sub-menu (`JOY-CON SETTINGS` / `PRO CON SETTINGS`) saat ganti kontroler, plus penyederhanaan inversi stik kiri lewat `INVERT LEFT STICK` (`OFF / X / Y / BOTH`).
- **Pembaruan Native `libnx` HD Rumble:** Ditingkatkan ke HD Rumble *dual-band* (frekuensi rendah + tinggi) dengan kurva *attack–decay* halus per frame, *soft-cap* amplitudo per jenis kontroler, profil getaran berbeda tiap senjata/kejadian (senjata ringan & berat, pukulan, tabrakan, ledakan, kereta, getaran mesin halus), efek arah **Stereo L/R**, opsi **`VIBRATION STRENGTH`** (`LOW 50%` / `NORMAL 75%` / `STRONG 100%`) dengan uji getar instan, dan pemutus anti-nyangkut otomatis saat Pause, HOME/Sleep, atau ganti kontroler.
- **Freecam Photo & Video Mode:** Dilengkapi **Mode Tripod / Kontrol CJ (`MINUS`)** dengan opsi **Track CJ (`R3`)**, **24 pose vanilla BYOA untuk CJ** lengkap dengan geser/tahan frame animasi (`L + D-pad ↑/↓`) serta putar arah hadap CJ meski dunia sedang Freeze (`L + D-pad ←/→`), Zoom/FOV (`D-pad ↑/↓`), kemiringan kamera/Roll (`R + D-pad ←/→`), **Time Scale** (`1.0x / 0.5x / 0.25x / Freeze`), **Clean HUD (`Y`)**, dan proteksi save (otomatis menutup Freecam sebelum menyimpan agar slow-mo tidak pernah bocor ke `GTASAsf*.b`).
- **Benchmark Mode (5 Pass):** Tersedia di `Debug Menu → SETTINGS → Run Benchmark (5 Passes)`. Menjalankan 5 pass deterministik (Grove Street, Vinewood, Downtown LS, Gant Bridge Hujan/Kabut, Las Venturas Strip Malam) dengan warmup streaming, **overlay 3 zona ala GTA V** (petunjuk keluar `B`, bar FPS bersegmen live, `AVG / 1% Low / ms`, bar RAM dinamis), **telemetri hardware read-only** (model Switch `V1 Erista / V2 Mariko / Lite / OLED` atau Emulator, versi HOS, clock CPU/GPU/RAM live lewat `GetClockRate` tanpa pernah mengubah profil `sys-clk`), tabel ringkasan hasil akhir, simpan laporan otomatis ke `sdmc:/switch/CarlNX/carlnx_benchmark.txt`, dan proteksi pemulihan Anti-"Blue Hell".

### Dari `v0.8.1 BETA` & `v0.8.0 BETA`
- **Widescreen 16:9 Proporsional:** HUD, radar, teks menu, dan peta pause mempertahankan rasio 4:3 tanpa gepeng (`WIDESCREEN` aktif secara default).
- **Debug Menu Lebih Lengkap (`L3 + R3`):** 101 misi utama, 31 skin karakter cerita, daftar interior, 35 titik teleport, sinkronisasi jam konsol real-time, dan `Cancel Mission`.
- **Remap Tombol Kustom & Gyro Aiming Opsional:** Pemetaan tombol terpisah untuk On-Foot & Vehicle pada `MODERN` dan `PS2 CLASSIC` tersimpan di `settings.ini`, ditambah bidikan sensor gerak (Gyro) untuk free-aim & senjata scope (OFF secara default).
- **Streaming Lebih Halus & Keluar Cepat:** Budget streaming dinamis hingga 128 MB, daur ulang memori tekstur & buffer upload Mesa, keluar ke HOME Menu kurang dari 1 detik, layar deteksi file kurang, dan rotasi 5 log.
- **Dukungan Mod Opsional (`CarlNX-Mods` — EKSPERIMENTAL):** Opsi ASI Loader ARM64, CLEO5 sandbox, dan ModLoader di PC GUI Installer `v0.8.1` (nonaktif secara default).

### Hub Pendamping & Fondasi Teruji
- **Update OTA Tanpa PC ([`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)):** Launcher homebrew Switch open-source & auto-updater terverifikasi SHA-256. Perbarui `gta_sa.nro` langsung via Wi-Fi dengan atomic swap & rollback otomatis — 100% BYOA.
- **Video Intro & Penyempurnaan Audio:** Pemutaran MPEG-1/MP2 native via MIT [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) (`0` dropped frames di Switch V2 stock), output OpenAL Soft `48000 Hz`, ganti stasiun radio non-blocking, cache beat-header Lowrider terkunci `30.0 FPS`, Walkman Mode (radio jalan kaki), dan User Tracks `dr_mp3`.
- **Layar Sentuh Handheld & Keyboard Cheat Native:** Navigasi sentuh `hidGetTouchScreenStates()` untuk menu/peta/Debug Menu, serta input cheat resmi PC v1.0 lewat keyboard native Switch (`swkbd`).
- **Diagnostik & Panduan Forwarder:** Logger RAM 64 KB non-blocking di core 2, crash dump `__libnx_exception_handler` (`addr2line`), telemetri SaltyNX opsional, ikon Switch **Kenney CC0**, dan panduan forwarder NRO-to-NSP BYO-keys lokal ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Status Saat Ini (`v0.9.1 BETA`)

| Komponen | Status | Detail |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot mulus lewat Title Takeover; auto-scale **720p Handheld / 1080p Docked**; HUD/radar/peta 16:9 proporsional; splash intro RenderWare native |
| **Video Intro (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Pemutaran native via MIT `pl_mpeg` (0 dropped frames di Switch V2 stock; fallback BYOA jika tidak ada) |
| **Gameplay & Minigame** | ✅ | `cdstream` stabil (`pread` + mutex); **58–60 FPS** (OC ringan) / **46–52 FPS rata-rata** (stock); minigame Lowrider terkunci **30.0 FPS**; Camera Gallery **142–153 ms** |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** memakai `audio/` PC v1.0; output native **`48000 Hz`**; ganti radio tanpa lag (`openal main=0 ms`) & perbaikan stall audio interior |
| **Walkman Mode & User Tracks** | ✅ | Radio jalan kaki (tab `AUDIO` di Debug Menu) + `.mp3` (`dr_mp3` + seek table), `.ogg`, `.wav` di `user/User Tracks/` |
| **Kontrol, UI, Gyro & HD Rumble** | ✅ | **UI Controller Setup** visual + deteksi **AUTO** Joy-Con/ProCon, **`MODERN` / `PS2 CLASSIC`**, remap per mode, **Gyro Aiming** opsional, dan **HD Rumble Dual-Band & Stereo L/R** (`VIBRATION STRENGTH`) |
| **Freecam Photo & Video Mode** | ✅ | Tripod / Kontrol CJ (`MINUS`), Track CJ (`R3`), **24 pose vanilla CJ**, scrub/freeze frame, zoom/roll, Time Scale (`1.0x–Freeze`), Clean HUD (`Y`), dan guard keamanan save |
| **Benchmark Mode & Telemetri** | ✅ | Benchmark 5 pass ala GTA V (`Debug Menu → SETTINGS`), bar FPS/RAM live, deteksi read-only model Switch / HOS / clock CPU-GPU-RAM, auto-save `carlnx_benchmark.txt` |
| **Layar Boot Check** | ✅ | Pemeriksaan ala mesin arcade di setiap start (10 detik, `A` / `+` untuk melewati), tes suara (`L3 + R3`), dan layar peringatan dengan beep jika file game hilang |
| **Upscaler / Penajaman** | 🧪 | **EKSPERIMENTAL**, default mati (`Debug Menu → SETTINGS`): **SGSR v1**, **FSR 1.0**, **AMD CAS**; HUD tetap di resolusi penuh. Sudah dites di Handheld Switch V2, belum di Docked |
| **Layar Sentuh Handheld** | ✅ | Sentuhan native C11 `libnx` untuk menu Pause/Utama, Peta (geser/cubit/waypoint) & Debug Menu; kursor PC disembunyikan; nonaktif saat gameplay & Docked |
| **Menu Debug, Cheat, Skin & Spawner** | ✅ | Tekan **`L3 + R3`** — overlay 2 kolom, keyboard cheat PC (`swkbd`), 17 cheat kendaraan + Jetpack, **Quick Spawner** (`46` ID), **Ped Spawner & Skin Changer** (31 skin cerita + `RESTORE CJ`), **Mission Selector** (101), **Interiors**, & 35 teleport |
| **Save / Load & Timpa Save** | ✅ | Save atomic `sdmc:/` — semua **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` (100% kompatibel PC v1.0) |
| **SaltyNX / Status Monitor** | ✅ | FPS & resolusi live (`720p`/`1080p`) langsung dari `gta_sa.nro` (butuh SaltyNX ≥ 0.7.0 & `SaltyNXOverlay=1` di `settings.ini`; default nonaktif) |
| **Logger Diagnostik & Laporan Crash** | ✅ | Logger 64 KB non-blocking core-2 (`user/carlnx.log`, rotasi 5 file), sidik jari HW/emulator, filter sleep & offset `addr2line` `__libnx_exception_handler` |
| **PC GUI Installer (`v0.8.1`)** | ✅ | Tetap di versi **`v0.8.1`** (Windows `--onedir` `.zip` EN/ID, cek PC v1.0 & 16-stream, **Tako**, **Jetpack Downgrader**, patcher `loadscs.txd`). Setelah instal, timpa `gta_sa.nro` dengan **`v0.9.1 BETA`** |
| **OTA Auto-Updater (`GantonLauncher`)** | ✅ | Hub pendamping Switch ([`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)) untuk update `.nro` via Wi-Fi terverifikasi SHA-256 tanpa PC |
| **Mod Manual & GXT** | ✅ | Mod pengganti file langsung (`gta3.img`, tekstur, data, `.gxt` Bahasa Indonesia, dll.) didukung |
| **CLEO & ModLoader (`CarlNX-Mods`)** | 🧪 | **EKSPERIMENTAL**, opsional, default nonaktif. Paket terpisah [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) (ASI Loader ARM64 `CarlNX-ASI.nro`, `CLEO5` sandbox & `ModLoader` bersama **FuraHan**); `gta_sa.nro` vanilla tetap bersih |

---

## 🚀 Unduh & Instalasi

> [!TIP]
> **Pemula dan bingung cara mengambil file PC v1.0 dari DVD, Steam, atau Rockstar Games Launcher?** Ikuti panduan langkah demi langkah berikut:
>
> [![Cara Dump GTA SA PC v1.0](https://img.shields.io/badge/Panduan%20Pemula-Cara%20Dump%20GTA%20SA%20PC%20v1.0%20(DVD%20%7C%20Steam%20%7C%20RGL)-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white)](readme-dump_ID.md)
>
> Tersedia dalam: [🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File game asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`; folder `audio` saja `>= 2.4 GB`)
  - *Punya salinan PC legal 1.01, 2.0 DVD, Steam, atau Rockstar Games Launcher?* Gunakan [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) berbasis patch open-source.
- **Penyimpanan Disarankan:** **microSD kelas A2** berformat **FAT32** untuk kecepatan streaming acak dan stabilitas HorizonOS terbaik.
- *(Opsional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand untuk telemetri FPS & resolusi live (set `SaltyNXOverlay=1` di `settings.ini`).
- Rilis resmi hanya mendistribusikan **`.nro`** (independen firmware, tanpa keygen lock). Untuk pintasan HOME Menu, ikuti panduan lokal di [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Opsi 1: Update untuk Pengguna Lama (`v0.9.1 BETA` — `.nro` Saja)
1. Unduh **`gta_sa.nro`** dari [**Rilis GitHub `v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1).
2. Salin dan timpa file `sdmc:/switch/CarlNX/gta_sa.nro` di kartu microSD Anda (aset game, `settings.ini`, dan save `GTASAsf1..8.b` tetap aman).
3. Jalankan **CarlNX** via **Title Takeover** (tahan `R` saat membuka game terpasang).

### Opsi 2: Instalasi Pertama Kali via PC GUI Installer (Windows)
> PC GUI Installer tetap menggunakan versi **`v0.8.1`** — cukup instal aset dulu lalu ganti `.nro`-nya ke `v0.9.1 BETA`.
1. Unduh **`CarlNX_v0.8.1_BETA.zip`** dari [rilis `v0.8.1`](https://github.com/Holymagi/CarlNX/releases) lalu ekstrak **`CarlNX_Installer_v0.8.1_win64.zip`** (pastikan folder `_internal/` tetap berada satu folder dengan `CarlNX_Installer.exe`).
2. Jalankan **`CarlNX_Installer.exe`** (mendukung bahasa **ID / EN** langsung), pilih folder **GTA: San Andreas PC v1.0** bersih dan folder tujuan `sdmc:/switch/CarlNX/` (opsional: pilih folder MP3 User Tracks).
   - *Catatan:* Installer otomatis mem-patch salinan `models/txd/loadscs.txd` di SD card dengan watermark intro CarlNX, peringatan anti-scam, dan QR Komunitas (file PC asli tidak pernah diubah).
3. Unduh **`gta_sa.nro`** dari [**`v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) lalu timpa `sdmc:/switch/CarlNX/gta_sa.nro`.
4. Jalankan **CarlNX** via **Title Takeover**!

### Opsi 3: Update Langsung di Switch Tanpa PC (`GantonLauncher`)
Setelah aset PC v1.0 terpasang di microSD, Anda bisa update `gta_sa.nro` langsung lewat Wi-Fi:
1. Unduh **`GantonLauncher.nro`** dari [**Holymagi/GantonLauncher Releases**](https://github.com/Holymagi/GantonLauncher/releases) dan taruh di `sdmc:/switch/GantonLauncher/GantonLauncher.nro`.
2. Buka **GantonLauncher** via **Title Takeover (Full RAM)**, hubungkan ke Wi-Fi, lalu tekan **`X` (CHECK UPDATE)** untuk mengunduh dan memasang update `.nro` terverifikasi SHA-256.

<details>
<summary><b>Opsi 4: Struktur Folder Manual (Klik untuk membuka)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Biner homebrew CarlNX v0.9.1 BETA
├── anim/                    # [Wajib] Dari PC v1.0
├── audio/                   # [Wajib] CONFIG, SFX, streams dari PC v1.0
├── data/                    # [Wajib] Dari PC v1.0
├── models/                  # [Wajib] Dari PC v1.0
├── movies/                  # [Opsional] Logo.mpg & GTAtitles.mpg dari PC v1.0 (pemutaran native pl_mpeg)
├── text/                    # [Wajib] Dari PC v1.0 (mod bahasa GXT ditaruh di sini)
├── carlnx_install.log       # Dibuat oleh CarlNX Installer
├── carlnx_benchmark.txt     # Laporan otomatis Benchmark Mode 5-pass
└── user/
    ├── Gallery/             # Foto kamera in-game
    ├── User Tracks/         # Musik kustom .mp3 / .ogg / .wav
    ├── alsoft.ini           # Konfigurasi OpenAL Soft otomatis
    ├── settings.ini         # Dibuat otomatis (Kontrol, Deadzone, HD Rumble, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Log diagnostik non-blocking (rotasi: carlnx.prev.log .. prev4.log)
    ├── carlnx_shaders.txt   # Daftar shader yang disiapkan saat start berikutnya (otomatis)
    └── GTASAsf1..8.b        # Slot savegame (kompatibel PC v1.0)
```

</details>

### Kontrol Cepat
- **`L3 + R3`**: Buka / Tutup **Menu Debug, Cheat, Skin, Walkman (`AUDIO`), Freecam & Benchmark** 2 kolom
  - **`SETTINGS → Run Benchmark (5 Passes)`**: Jalankan benchmark 5-pass ala GTA V (tekan `B` untuk batal bersih)
  - **`SETTINGS → Upscaler / Sharpening`**: `OFF` / `AMD CAS` / `SGSR v1` / `FSR 1.0` (eksperimental)
  - **`PLAYER → Enter PC Cheat Code (Keyboard)`**: Ketik kode cheat resmi PC v1.0 lewat keyboard native Switch (`swkbd`)
- **Freecam Photo & Video Mode** *(via Debug Menu → `FREECAM`)*:
  - **`MINUS`**: Pindah **Camera Mode ↔ Control CJ (Tripod)** (`R3` mengaktifkan **Track CJ** saat Tripod)
  - **`X`**: Ganti **Time Scale** (`1.0x → 0.5x → 0.25x → Freeze`) | **`Y`**: Toggle **Clean HUD**
  - **`D-pad ←/→`**: Ganti 24 pose CJ | **`D-pad ↑/↓`**: Zoom (FOV) | **`L + D-pad ←/→`**: Putar CJ | **`L + D-pad ↑/↓`**: Geser frame pose | **`R + D-pad ←/→`**: Miringkan kamera (Roll) | **`R + D-pad ↑/↓`**: Tahan/Loop pose & Reset zoom/roll
- **Options → Controller Setup**: Diagram **Joy-Con / ProCon** (`AUTO` detect), **`MODERN` / `PS2 CLASSIC`**, **`VIBRATION STRENGTH`**, **`STICK DEADZONE`**, **`INVERT LEFT STICK`**, **`Redefine Controls`**, dan **`GYRO AIMING`**.
- **Layar Sentuh Handheld**: Ketuk menu Pause/Utama & slider; geser untuk pan, cubit 2 jari untuk zoom, dan tahan lama untuk waypoint di Peta; ketuk & geser di dalam Debug Menu.
- **`ZL` / `ZR`**: Bidik / Lock-On (indikator HP NPC 3 segitiga) & Tembak *(Jalan Kaki, termasuk senjata scope)*; Rem/Mundur & Gas Analog *(Kendaraan)*.
- **`L` / `R` / `A` (Kendaraan)**: Lihat Kiri (`L`), Lihat Kanan (`R`), Lihat Belakang (`L + R`), Rem Tangan (`A`).

---

## 🏗️ Arsitektur & Kompilasi dari Source

CarlNX menjaga kompatibilitas desktop upstream sambil mengisolasi kode Nintendo Switch (`#ifdef __SWITCH__`) dalam lapisan platform yang rapi:
- **Inti Engine & Game (`src/Game/`)**: Dikompilasi ketat di `-std=gnu++98` (mengikuti `sa_modern`), termasuk `CarlNXDebugMenu`, `CarlNXWalkman`, `CarlNXTouch`, `CarlNXPose`, dan `CarlNXBenchmark`.
- **Isolasi C11 HorizonOS (`port/linux/platform/switch_boot.c`, `switch_pcb.c`, `switch_saltynx.c`, `switch_diag.c`)**: Mengisolasi header `libnx`, pembacaan model/HOS/clock `clkrst` *read-only*, crash dump `__libnx_exception_handler`, keyboard cheat `swkbd`, pembungkus `SDL_OpenAudioDevice` `48000 Hz`, HD Rumble dual-band `HidVibrationDeviceHandle`, input sentuh `hidGetTouchScreenStates()`, dan telemetri SaltyNX di balik hook `extern "C"`.
- **Grafis, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2, `cdstream` asinkron `pread` + mutex, OpenAL Soft 1.21.1 + Vorbis + `dr_mp3`, dan MIT `pl_mpeg` (`port/linux/movie/`).
- **Alat BYOA Open-Source (`tools/installer/`)**: Installer Python (`CustomTkinter` + `Pillow`) `--onedir` dan patcher `.txd` RenderWare (`carlnx_txd_patcher.py`).

### Cross-Compile `.nro` dengan devkitPro (`devkitA64`)
Pasang **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), lalu jalankan di shell MSYS2 / Linux devkitPro:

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

File hasil: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk panduan gaya kode dan PR.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod ganti file manual berfungsi?**
  **Ya.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, data, dan paket bahasa `.gxt` (termasuk Bahasa Indonesia) berfungsi jika diterapkan ke file PC v1.0 Anda sebelum disalin ke Switch. *(Mod berat bersifat DWYOR dan umumnya berjalan di kisaran 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) didukung?**
  **Dalam pengembangan aktif / EKSPERIMENTAL.** Plugin `.asi` x86 Windows tidak dapat berjalan native di Switch; repositori terpisah [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) menyediakan port ARM64 native dari **Ultimate ASI Loader** (`CarlNX-ASI.nro`), **CLEO5** sandbox, dan **ModLoader** bersama **FuraHan**. Paket mod harus sesuai dengan versi `gta_sa.nro` dan `gta_sa.elf.symbols.txt` yang cocok — selalu cadangkan save Anda terlebih dulu.

---

## 🛡️ Catatan Antivirus & Checksum SHA-256

### Biner `v0.9.1 BETA` (Rilis Terbaru)
| File (`v0.9.1 BETA`) | Ukuran | SHA-256 |
| :--- | :---: | :--- |
| `gta_sa.nro` | `12.99 MiB` (`13.622.385` byte) | `a7c5e079ae1bdf52c1457d0310355b8328feffe2cad1089a8ac042132bd6cd4d` |
| `gta_sa.elf.symbols.txt` *(untuk laporan crash & mod, tidak wajib untuk bermain)* | `2.80 MiB` (`2.941.059` byte) | `683779fb757cae584b02fcb9c17a6c95d9517c12c5ffb50eee29f1852a3d197f` |

<details>
<summary><b>Checksum PC GUI Installer v0.8.1 BETA & Catatan Antivirus (Klik untuk membuka)</b></summary>

> [!NOTE]
> **Info False-Positive `CarlNX_Installer`:** Installer Windows dikemas dengan **PyInstaller `--onedir --noupx`** dalam arsip `.zip` bersih dengan metadata PE `FileVersionInfo`. Karena merupakan build open-source tanpa sertifikat code-signing berbayar, beberapa mesin heuristik di VirusTotal mungkin memberi peringatan palsu (tercatat **Undetected** di SentinelOne Static ML, BitDefender, CrowdStrike, Avast, AVG, Windows Defender, dan ClamAV). Anda selalu dapat memeriksa atau menjalankan kode Python-nya langsung: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py).

| File (`v0.8.1 BETA`) | Ukuran | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *(paket)* | `21.98 MiB` | `876af8862d256cc8588f73f7ea271c4ca3419f00aadd3c77a210ab758308ada3` |
| `CarlNX_Installer_v0.8.1_win64.zip` *(dalam paket)* | `15.53 MiB` | `c8bc40bd0c40f0950d0fe6ea80789f7efa04cbb3671e7fe7f0439238fc233948` |
| `CarlNX_Installer.exe` *(dalam ZIP installer)* | `3.36 MiB` | `1bbccceb4ae53cf48f8e878eb18ec9b0db78a8ddc9bc82d1db9d66b2fbacf5f1` |
| `gta_sa.nro` *(v0.8.1)* | `12.77 MiB` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *(v0.8.1, untuk mod)* | `2.78 MiB` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

</details>

---

## 🐞 Masalah yang Diketahui
- Terkadang terjadi jeda singkat (*hitch*) saat teleport cepat atau mengebut di San Fierro akibat upload tekstur/buffer Mesa/nouveau (sudah ditekan lewat pool buffer upload, daur ulang tekstur, dan budget streaming 128 MB).
- Di mode Freecam Tripod, Sniper, RPG, dan kamera foto membutuhkan sudut pandang orang pertama sehingga tidak dapat ditembakkan saat kamera terkunci; detail objek jauh juga berkurang jika CJ berjalan terlalu jauh dari tripod.
- Meledakkan pesawat dari Debug Menu saat cutscene penerbangan dapat membuat HUD dan tombol Start terkunci hingga direset oleh aktivitas lain.
- Upscaler eksperimental belum dites di mode Docked, termasuk dock/undock saat upscaler aktif. Jika bermasalah, isi `DbgUpscaler=0` di `settings.ini`.
- `CarlNX-Mods` bersifat eksperimental dan memerlukan file simbol yang cocok dengan rilisnya.

---

## 🛠️ Roadmap

### Aktif & Mendatang
- **`v0.9.1 BETA` (Permainan Lebih Mulus, Boot Check & Upscaler Eksperimental) — Update Fitur Terakhir Sebelum `v1.0.0`**
  - [x] **Persiapan Shader & Tekstur**: 85 shader bawaan, daftar shader per pemain, dan stok tekstur kecil untuk mengurangi patah-patah
  - [x] **Boot Check ala Mesin Arcade**: Pemeriksaan konsol dan file game, tes suara, serta layar peringatan file hilang dengan beep
  - [x] **Upscaler Eksperimental (default OFF)**: AMD CAS, SGSR v1, dan FSR 1.0 di Debug Menu *(Frame Generation sengaja dilewati karena batas hardware Tegra X1)*
  - [x] **Feature Freeze**: Mulai dari sini hingga `v1.0.0` hanya ada perbaikan bug
- **`v1.0.0 RC1 – RC3` (Release Candidates)**
  - [ ] **Dua Opsi Kecil (sedang dites)**: `VSYNC` di `Options → Display → Advanced`, dan `Upscaler Mode` (QUALITY 67% / BALANCED 59% / PERF 50% / ULTRA 33%) untuk SGSR v1 dan FSR 1.0 di Debug Menu
  - [ ] **Uji Stres Hardware & QA Menyeluruh**: Pengujian sesi panjang di Switch V1/V2/Lite/OLED, kompatibilitas penuh save PC v1.0, misi cerita, minigame, dan stabilitas sleep/wake
  - [ ] **Hanya Perbaikan Blocker Kritis**: Putaran stabilisasi bersih tanpa perubahan arsitektur
- **`v1.0.0 Stable` (Rilis Stabil Pertama)**
  - [ ] **Port Native Switch Siap Pakai**: Biner final `gta_sa.nro` + installer BYOA & Launch Trailer
  - [ ] **Ekosistem Resmi `CarlNX-Mods`**: **CLEO5** sandbox, **ModLoader**, dan **Ultimate ASI Loader** (`CarlNX-ASI.nro`) ARM64 native bersama **FuraHan**
- **Pasca-`v1.0.0` (`v1.0.1` / `v1.2.0` & Jangka Panjang)**
  - [ ] **`v1.0.1`**: Dukungan CJK / Multi-Bahasa UTF-8/GBK di `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
  - [ ] **`v1.2.0`**: Integrasi penuh **PlayStation 2 Menu Style** & Display Settings aman C++98 dengan fallback GXT
  - [ ] **Riset Jangka Panjang**: Evaluasi migrasi backend grafis **`deko3d`**, dukungan codec **Opus** untuk User Tracks, & perluasan alat `CarlNX-Mods`

<details>
<summary><b>Rilis Selesai (v0.2.0 – v0.9.0 RC)</b></summary>

- [x] **`v0.9.0 RC`**: UI Controller Setup dengan auto-detect, HD Rumble dual-band & Stereo L/R (`VIBRATION STRENGTH`), Freecam Photo & Video Mode (24 pose CJ vanilla), dan Benchmark Mode 5 pass dengan telemetri read-only
- [x] **`v0.8.1 BETA`**: Widescreen Fix 16:9 proporsional, perluasan Debug Menu (101 misi, 31 skin cerita, interior, 35 teleport, Freecam), streaming 128 MB & daur ulang tekstur, keluar < 1 detik, layar file kurang, rotasi 5 log, dan opsi `CarlNX-Mods` di installer PC
- [x] **`v0.8.0 BETA`**: Remap tombol On-Foot & Vehicle per mode, Gyro Aiming six-axis `libnx` opsional, pool buffer upload tekstur Mesa 64 KB, perbaikan putus kontroler & lifecycle
- [x] **`v0.7.0 BETA`**: Logging diagnostik non-blocking core-2 + sidik jari HW/emulator + crash offset `__libnx_exception_handler`, pemutaran video intro MIT `pl_mpeg` (0 dropped frames), cache beat-header Lowrider 30.0 FPS + wrapper OpenAL `48000 Hz` + ganti radio non-blocking + Camera Gallery 142–153 ms, keyboard cheat PC `swkbd` + 17 cheat kendaraan + tab `SPAWNER` (`46` ID), dan installer publik `v0.7.0` (**Tako**, **Jetpack Downgrader**, splash anti-scam)
- [x] **`v0.6.0 BETA`**: Perombakan Debug/Cheat Menu 2 kolom + Ped Spawner & Skin Changer (`RESTORE CJ`), Walkman Mode + penguatan User Tracks, navigasi layar sentuh Handheld, perbaikan heap overrun `ES2Shader::Select()`, dan panduan NRO-to-NSP Forwarder
- [x] **`v0.5.0 BETA`**: Perbaikan stall audio interior ~2.8 detik, `alsoft.ini`, seek table `dr_mp3`, deadzone radial 2D & toggle `MODERN`/`PS2 CLASSIC`, kalibrasi analog `ZL`/`ZR`, telemetri SaltyNX, dan installer `--onedir` `.zip`
- [x] **`v0.4.0 – v0.4.1 BETA`**: Windows GUI Installer dwibahasa (**EN / ID**), Debug & Cheat Menu 2 kolom (`L3 + R3`), indikator HP NPC 3 segitiga, tembak senjata scope, patcher splash TXD BYOA & installer `--noupx`
- [x] **`v0.2.0 – v0.3.1 BETA`**: Boot Switch asli, save atomic 8 slot `sdmc:/`, audio OpenAL Soft + Vorbis, User Tracks `dr_mp3`, ikon Switch Kenney, HD Rumble `libnx`, `cdstream` stabil (`pread` + mutex), dan keluar bersih

</details>

---

## 🐛 Pelaporan Bug
Saat membuka issue untuk crash, freeze, atau bug performa/audio, mohon sertakan:
1. Model Switch, versi firmware / Atmosphere, detail kartu microSD, dan profil clock (stock vs. OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` Anda (serta `carlnx.prev.log` + laporan crash Atmosphère jika crash) dari `sdmc:/switch/CarlNX/user/`, ditambah `carlnx_benchmark.txt` (jika terkait performa) atau `carlnx_install.log` dari `sdmc:/switch/CarlNX/`.

---

## 🤝 Komunitas, Dukungan & Kredit

Kami menyambut **Beta Tester perangkat Switch asli** dan **Developer C++ / Switch Homebrew**! Mohon baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Hub OTA Pendamping (`GantonLauncher`)**: [https://github.com/Holymagi/GantonLauncher](https://github.com/Holymagi/GantonLauncher)
- **Discord** *(Ganton Project / NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Grup WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Saluran WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Donasi Opsional (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — mendukung pembayaran **Indonesia & Internasional** (Kartu, QRIS, e-wallet) *(100% opsional — CarlNX akan selalu gratis dan open-source)*

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi C++ upstream GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Toolchain homebrew Nintendo Switch
- **OpenAL Soft** — Backend pemutaran audio
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Dekoder MPEG-1/MP2 single-header MIT untuk video intro
- **[MasaGratoR](https://github.com/masagrator)** — Protokol SaltyNX & Status Monitor Overlay
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS & FSR 1.0** (`MIT`) dan **[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr) (Qualcomm)** (`BSD-3-Clause`) — Shader untuk upscaler eksperimental ([`docs/third-party.md`](docs/third-party.md))
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon tombol input Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 single-header untuk User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Downgrader PC v1.0 berbasis patch open-source yang direkomendasikan di installer (tautan eksternal, tidak dibundel)
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Pengembang utama, port Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Co-developer & pengujian beta (GInput, referensi logging diagnostik via `Fura3DXPlus`, port ARM64 **`CarlNX-Mods`** ASI Loader / CLEO5 / ModLoader)
- **Beta Tester & Komunitas** — **Poro**, **Makiii**, **wwwwwe4331**, **Young Fellas**, **Rain (`rainftp`)**, **multifucctional**, **TwinFauza**, **StevensND** (referensi overlay SaltyNX), **Maulana Alif Ramadhan** (mod GXT Bahasa Indonesia teruji di CarlNX), serta seluruh komunitas Ganton Project / NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur, debugging & bantuan kode)
- **Gemini** — Kontributor AI (debugging, analisis log telemetri, perencanaan rilis & dokumentasi)

---

## 📄 Lisensi

- **CarlNX (Project Ganton)** lapisan platform Nintendo Switch (`port/linux/`), skrip build, alat installer BYOA (`tools/installer/`), dan dokumentasi:
  **Hak Cipta © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** dan para kontributornya.

Seluruh kode sumber asli dan alat dalam repositori ini adalah perangkat lunak bebas berlisensi **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — lihat berkas [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup dan tidak memberikan hak atas:
- **Grand Theft Auto: San Andreas**: Seluruh berkas executable, data, audio, dan aset asli game adalah milik Rockstar Games dan Take-Two Interactive. Nol data game berhak cipta atau ROM yang disertakan — **strictly BYOA**.
- **Pustaka, alat & aset pihak ketiga**: Pustaka di `thirdparty/` dan `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, dll.), `devkitPro`/`libnx`, `OpenAL Soft`, ikon Switch **Kenney** (`CC0`), dan alat eksternal (seperti **Jetpack Downgrader**) tetap tunduk pada lisensinya masing-masing.

