<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b> • <a href="README_ZH.md">🇨🇳 中文</a> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>Port Native Open-Source Nintendo Switch (HorizonOS / ARM64) untuk Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Dibangun dengan C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, dan <code>OpenAL Soft</code> — berbasis dekompilasi cocok <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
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
  <a href="#-unduh--pemasangan">Unduh & Pemasangan</a> •
  <a href="#-status-saat-ini-v070-beta">Status</a> •
  <a href="#-arsitektur--kompilasi-dari-sumber">Kompilasi Sumber</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#-pemberitahuan-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#-peta-jalan-roadmap">Roadmap</a> •
  <a href="#-komunitas-dukungan--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Penafian, Kebijakan BYOA & Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk mendapatkan CarlNX atau menyebarkannya di balik paywall/shortlink berbayar (link cuan).
> - **Strictly BYOA (Bawa Aset Sendiri):** Tidak ada satu pun aset game berhak cipta milik Rockstar Games / Take-Two Interactive, file executable, paket `.nsp`, atau `prod.keys` yang disimpan di repositori ini maupun di GitHub Releases. Kamu wajib menyediakan file **GTA: San Andreas PC v1.0** milik sendiri yang diperoleh secara legal.
> - **Cakupan Dukungan:** Bantuan pemecahan masalah hanya diberikan untuk instalasi PC v1.0 bersih yang terverifikasi. Salinan bajakan atau yang sudah dipasangi banyak mod bersifat **DWYOR** (risiko ditanggung sendiri).
> - *"NX"* merujuk khusus pada **Nintendo Switch** (nama kode Nintendo untuk konsol tersebut) dan tidak berafiliasi dengan grup lain mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover:** Selalu tahan tombol **`R`** saat membuka game Switch apa saja untuk masuk ke Homebrew Menu dengan akses **Full RAM**. **Applet Mode (Album) TIDAK didukung.**

---

## ✨ Sorotan Utama (`v0.7.0 BETA`)

### Yang Baru di `v0.7.0 BETA`
- **Perombakan Log Diagnostik & Laporan Crash:** Logger RAM 64 KB non-blocking di core 2 (menghilangkan stutter berkala setiap 10 detik akibat flush ke SD), sidik jari hardware/emulator Switch yang aman privasi, audit config/path saat startup, perekaman penuh error `stderr`/OpenAL/GL/pool, serta dump crash `__libnx_exception_handler` dengan offset `addr2line` relatif terhadap `.nro` & 32 *breadcrumbs*.
- **Pemulihan Video Intro Boot:** Pemutaran MPEG-1/MP2 ringan menggunakan [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) berlisensi MIT (`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`) untuk `movies/Logo.mpg` dan `movies/GTAtitles.mpg` bawaan pengguna dengan letterbox rasio asli, fitur skip aman dari drift 150 ms (stik analog diabaikan), penutupan bersih saat keluar lewat tombol HOME, serta fallback BYOA satu baris jika file tidak ada (terverifikasi di Switch V2 clock Handheld standar dengan **0 dropped frames**).
- **Penyempurnaan Frame Pacing & Audio:** Caching header track SD untuk minigame Lowrider/ritme (**terkunci `30.0 FPS`** di 10 jendela ukur vs 16–17 FPS sebelumnya; 503.281 panggilan / 91 baca SD), ganti stasiun radio non-blocking (**`openal main=0 ms`** vs macet 1,3–1,4 detik sebelumnya), wrapper output SDL OpenAL native Switch **`48000 Hz`**, pembacaan Galeri Kamera satu kali langsung di tempat (`142–153 ms`, ~6,5× lebih cepat dibanding freeze 1,1 detik), profiling `rq_wait` (memastikan kompilasi shader `0 ms` saat berkendara/teleport), dan penyaringan jeda sleep/wake (`>= 10 s` dicatat sebagai `[Lifecycle] Suspended`).
- **Keyboard Cheat PC Native & Quick Vehicle Spawner:** Input kode cheat resmi PC v1.0 lewat `swkbd` C11 `libnx` (1 baris alfanumerik 32 karakter, debounce 250 ms setelah keyboard ditutup, umpan balik `TIMES_CHEATED`, teks yang diketik tidak pernah dicatat ke log), seluruh **17 cheat kendaraan PC resmi** + pintasan Jetpack (perbaikan Monster `556`, Hotring A/B `502`/`503`, dan Tanker + trailer melalui `CCheat::TankerCheat()`), serta tab **`SPAWNER`** baru di Debug Menu (`46` ID `ModelIds.h` terverifikasi meliputi Motor termasuk BMX, Mobil Populer termasuk Patriot, dan Pesawat/Perahu).
- **Installer GUI PC Publik (`v0.7.0`):** Pembaruan paket Windows `--onedir` `.zip` (`19.16 MiB`), tautan donasi **Tako** (Indonesia & Internasional: Kartu, QRIS, e-wallet), penggantian tautan downgrader lama yang mati dengan [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) open-source berbasis patch (mendukung salinan resmi 1.01, 2.0 DVD, Steam, Rockstar Games Launcher), dan pembaruan peringatan anti-scam pada `splash_nvidia_qr.jpeg`.

### Fondasi Teruji (dari `v0.6.0 BETA` dan sebelumnya)
- **Menu Debug, Cheat & Pengganti Skin 2-Kolom (`L3 + R3`)** dengan pratinjau dunia/skin langsung, cakupan `CCheat` berkategori, **Ped Spawner & Safe Player Skin Changer** (`RESTORE CJ`), serta penyimpanan permanen di `settings.ini`.
- **Radio Jalan Kaki ("Mode Walkman") & Penguatan User Tracks** lewat tab **`AUDIO`** tanpa tambahan sumber OpenAL, lengkap dengan kelanjutan radio antar kendaraan (fallback `RS_POLICE_BAND`), pengaman skip cepat, dan perbaikan crash/batas FPS `GetBeatInfo`.
- **Navigasi Layar Sentuh Handheld Native** (`hidGetTouchScreenStates()`) untuk menu Pause/Utama, Peta Pause (geser pan, cubit 2 jari untuk zoom, tekan lama untuk waypoint), Debug Menu, dan skip intro — dinonaktifkan total saat gameplay normal dan mode Docked, dengan kursor mouse PC disembunyikan.
- **Penguatan Render Queue, Audio & Telemetri:** Perbaikan *heap overrun* `ES2Shader::Select()` (reservasi 2.048 byte + pertumbuhan dinamis), perbaikan audio interior senyap, deadzone radial 2D + pilihan layout `MODERN`/`PS2 CLASSIC`, telemetri C11 **SaltyNX / Status Monitor** native, HD Rumble, ikon Switch **Kenney CC0**, serta panduan lokal BYO-keys forwarder NRO-ke-NSP ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Status Saat Ini (`v0.7.0 BETA`)

| Komponen | Status | Detail |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot mulus lewat Title Takeover; penskalaan otomatis **720p Handheld / 1080p Docked**; splash intro RenderWare native |
| **Video Intro (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Pemutaran native via `pl_mpeg` berlisensi MIT (0 dropped frames di Switch V2 clock standar; fallback BYOA jika tidak ada) |
| **In-Game / Free Roam & Minigame** | ✅ | `cdstream` stabil (`pread` + mutex); overrun render-queue teratasi; **58–60 FPS** (OC ringan) / **rata-rata 46–52 FPS** (standar); minigame Lowrider terkunci **30.0 FPS**; Galeri Kamera **142–153 ms** |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** dari `audio/` PC v1.0; output native **`48000 Hz`**; pindah stasiun radio non-blocking (`openal main=0 ms`) & jeda interior senyap teratasi |
| **Mode Walkman (Radio Jalan Kaki)** | ✅ | Memakai ulang stream radio bawaan saat jalan kaki (tab `AUDIO` di Debug Menu), mengalah ke ambiens interior, tersambung ke kendaraan & tersimpan di `settings.ini` |
| **Pemutar User Tracks** | ✅ | `.mp3` (`dr_mp3` + seek table), `.ogg`, `.wav` di `user/User Tracks/`; pengaman skip cepat & perbaikan FPS/crash `GetBeatInfo` |
| **Layar Sentuh Handheld** | ✅ | Sentuhan native C11 `libnx` untuk menu Pause/Utama, Peta (pan/pinch/waypoint) & Debug Menu; kursor PC tersembunyi; nonaktif saat gameplay & Docked |
| **Menu Debug, Cheat, Skin & Spawner** | ✅ | Tekan **`L3 + R3`** — overlay 2 kolom, input cheat PC `swkbd` native, 17 cheat kendaraan + Jetpack, **Quick Spawner** (`46` ID terverifikasi), **Ped Spawner & Safe Skin Changer** (`RESTORE CJ`) |
| **Simpan / Muat & Timpa Save** | ✅ | Penyimpanan atomik `sdmc:/` — seluruh **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` (100% kompatibel dengan PC v1.0) |
| **Kontrol, Pertarungan & Getar** | ✅ | Deadzone radial 2D, pilihan **`MODERN` / `PS2 CLASSIC`**, kalibrasi analog `ZL`/`ZR`, HD Rumble, ikon Switch & senjata berteropong |
| **SaltyNX / Status Monitor** | ✅ | FPS & resolusi langsung (`720p`/`1080p`) di Status Monitor / Ultrahand langsung dari `gta_sa.nro` (butuh SaltyNX ≥ 0.7.0) |
| **Log Diagnostik & Laporan Crash** | ✅ | Logger 64 KB non-blocking di core 2 (`user/carlnx.log` / `carlnx.prev.log`), sidik jari HW/emulator, filter sleep & offset `addr2line` `__libnx_exception_handler` |
| **Installer GUI PC (`v0.7.0`)** | ✅ | Dwi-bahasa **EN / ID** Windows `--onedir` `.zip` (`19.16 MiB`), metadata PE, cek PC v1.0 & 16 stream (`>= 2.4 GB`), **Tako**, **Jetpack Downgrader**, patcher anti-scam `loadscs.txd` |
| **Efek Visual PS2** | ✅ | Paket aset murni opsional (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — tanpa penurunan FPS |
| **Mod Manual & GXT** | ✅ | Mod pengganti file langsung (`gta3.img`, tekstur, data, `.gxt`) didukung |
| **CLEO & ModLoader (`CarlNX-Mods`)** | 🧪 | Dikembangkan di repositori pendamping terpisah **`CarlNX-Mods`** (ASI Loader `CarlNX-ASI.nro`, `CLEO5` tersandbox ARM64, & `ModLoader` bersama **FuraHan**); menjaga `gta_sa.nro` vanilla tetap bersih, berpasangan dengan file `.symbols.txt` resmi mulai `v0.8.0+` |

---

## 🚀 Unduh & Pemasangan

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File game asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`, `>= 2.4 GB`)
  - *Punya salinan resmi PC 1.01, 2.0 DVD, Steam, atau Rockstar Games Launcher?* Gunakan [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) open-source berbasis patch (tautannya juga tersedia di dalam installer).
- **Penyimpanan Disarankan:** **microSD berperingkat A2** berformat **FAT32** untuk kecepatan baca acak (*streaming*) optimal dan stabilitas HorizonOS
- *(Opsional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand untuk telemetri FPS & resolusi langsung (berjalan langsung dari `gta_sa.nro`)
- Rilis resmi hanya mendistribusikan **`.nro`** (independen dari versi firmware, tanpa kunci keygen). Jika ingin pintasan di HOME Menu, ikuti panduan lokal dengan kunci milik sendiri di [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Opsi 1: Installer GUI PC (Disarankan — Windows)
1. Unduh **`CarlNX_v0.7.0_BETA.zip`** dari [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) lalu ekstrak. Paket ini berisi **`gta_sa.nro`** dan **`CarlNX_Installer_v0.7.0_win64.zip`**.
   - Ekstrak juga **`CarlNX_Installer_v0.7.0_win64.zip`** dan biarkan folder `_internal/` berdampingan dengan `CarlNX_Installer.exe` (jangan pindahkan `.exe` sendirian).
   - *Upgrade dari versi CarlNX lebih lama?* Cukup timpa `sdmc:/switch/CarlNX/gta_sa.nro` dengan `gta_sa.nro` yang baru; tidak perlu instal ulang dari awal.
2. Jalankan **`CarlNX_Installer.exe`** (mendukung ganti bahasa **EN / ID** langsung; otomatis mendeteksi `gta_sa.nro` jika diletakkan di sebelah folder atau di `switch/CarlNX/`).
3. Pilih folder asli **GTA: San Andreas PC v1.0** dan folder tujuan di SD Switch (`sdmc:/switch/CarlNX/`).
   - *Catatan:* Installer otomatis mem-patch salinan `models/txd/loadscs.txd` di kartu SD dengan watermark intro CarlNX, peringatan anti-scam, dan QR Komunitas 1:1 (file asli di PC tidak pernah diubah).
4. *(Opsional)* Aktifkan **Efek Visual PS2** dan/atau pilih folder **MP3 User Tracks** kamu.
5. Pastikan `sdmc:/switch/CarlNX/gta_sa.nro` sudah ada di tempatnya, lalu jalankan **CarlNX** lewat **Title Takeover**!

<details>
<summary><b>Opsi 2: Struktur Folder Manual (Klik untuk membuka)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Binary homebrew CarlNX
├── anim/                    # [Wajib] Dari PC v1.0
├── audio/                   # [Wajib] CONFIG, SFX, streams dari PC v1.0
├── data/                    # [Wajib] Dari PC v1.0
├── models/                  # [Wajib] Dari PC v1.0
├── movies/                  # [Opsional] Logo.mpg & GTAtitles.mpg dari PC v1.0 (pemutaran pl_mpeg native)
├── text/                    # [Wajib] Dari PC v1.0 (mod bahasa GXT ditaruh di sini)
└── user/
    ├── User Tracks/         # Musik kustom .mp3 / .ogg / .wav
    ├── alsoft.ini           # Config OpenAL Soft (dibuat otomatis)
    ├── settings.ini         # Dibuat otomatis (Kontrol, Deadzone, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Log diagnostik runtime non-blocking (rotasi ke carlnx.prev.log)
    ├── carlnx_install.log   # Dibuat oleh CarlNX Installer
    └── GTASAsf1..8.b        # Slot savegame (kompatibel PC v1.0)
```

</details>

### Kontrol Cepat
- **`L3 + R3`**: Buka / Tutup menu 2 kolom **Debug, Cheat, Skin, Walkman (`AUDIO`) & Quick Spawner (`SPAWNER`)**
  - Di tab **`PLAYER`**: Pilih **`Enter PC Cheat Code (Keyboard)`** untuk mengetik kode cheat resmi PC v1.0 lewat keyboard native Switch (`swkbd`)
- **Layar Sentuh Handheld**: Ketuk menu Pause/Utama & slider; seret untuk menggeser peta, cubit 2 jari untuk zoom, dan tekan lama untuk pasang waypoint; ketuk tab/item & seret untuk menggulir di Debug Menu
- **Options → Controller Setup**: Beralih antara tata letak **`MODERN`** dan **`PS2 CLASSIC`** serta atur **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Bidik / Kunci Target (dengan indikator darah NPC 3 segitiga) & Tembak *(Jalan Kaki, termasuk senjata berteropong)*; Rem/Mundur & Gas Analog *(Kendaraan)*
- **`L` / `R` / `A` (Kendaraan)**: Lihat Kiri (`L`), Lihat Kanan (`R`), Lihat Belakang (`L + R`), Rem Tangan (`A`)

---

## 🏗️ Arsitektur & Kompilasi dari Sumber

CarlNX mempertahankan kompatibilitas desktop upstream sembari mengisolasi kode Nintendo Switch (`#ifdef __SWITCH__`) ke dalam lapisan platform yang bersih:
- **Engine & Inti Game (`src/Game/`)**: Dikompilasi ketat menggunakan `-std=gnu++98` (mengikuti `sa_modern`), termasuk `CarlNXDebugMenu`, `CarlNXWalkman`, dan `CarlNXTouch`.
- **Isolasi HorizonOS C11 (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`)**: Mengisolasi header `libnx`, kueri sidik jari sistem/hardware, dump crash `__libnx_exception_handler`, keyboard cheat PC `swkbd` (`PortSwitchShowCheatKeyboard()`), wrapper waktu-taut `SDL_OpenAudioDevice` `48000 Hz`, HD Rumble `HidVibrationDeviceHandle`, pembacaan layar sentuh `hidGetTouchScreenStates()`, serta telemetri IPC/shared-memory SaltyNX di balik hook `extern "C"` untuk mencegah konflik ABI C++98/C11.
- **Grafis, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR dengan reservasi uniform queue diperkuat & pertumbuhan dinamis), `cdstream` asinkron `pread` + mutex, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` User Tracks, dan `pl_mpeg` MIT tersemat (`port/linux/movie/`) untuk pemutaran intro.
- **Perkakas BYOA Open-Source (`tools/installer/`)**: Installer Python (`CustomTkinter` + `Pillow`) `--onedir` yang dapat diaudit terbuka (`build_public.ps1`, `version_info.txt`, `v0.7.0`, tautan Tako & Jetpack Downgrader) serta patcher splash RenderWare `.txd` (`carlnx_txd_patcher.py`).

### Kompilasi Silang `.nro` dengan devkitPro (`devkitA64`)
Pasang **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), lalu jalankan di shell devkitPro MSYS2 / Linux:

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
  -DGTASA_NRO_VERSION=0.7.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Binary keluaran: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk gaya kode, alur branch, dan panduan PR.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod pengganti file manual bisa jalan?**
  **Ya.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, ubahan data, dan paket bahasa `.gxt` kustom dapat berjalan bila diterapkan langsung ke file PC v1.0 kamu sebelum disalin ke Switch. *(Setup mod berat bersifat DWYOR dan umumnya berjalan sekitar 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) didukung?**
  **Dalam pengujian aktif melalui repositori pendamping terpisah (`CarlNX-Mods`).** Plugin `.asi` x86 Windows standar tidak bisa langsung berjalan di Switch, sehingga port native ARM64 untuk **Ultimate ASI Loader** (`CarlNX-ASI.nro`), **CLEO5** (tersandbox ke direktori CarlNX), dan **ModLoader** sedang dikembangkan bersama **FuraHan** sebagai launcher mandiri opsional. Ini menjaga `gta_sa.nro` vanilla tetap benar-benar bersih; mulai `v0.8.0+`, rilis resmi akan menyertakan file `gta_sa.elf.symbols.txt` yang cocok untuk `CarlNX-Mods`, diikuti integrasi installer opsional pada `v0.8.1`.

---

## 🛡️ Pemberitahuan Antivirus & Checksum SHA-256

> [!NOTE]
> **Info False-Positive `CarlNX_Installer`:** Mulai `v0.5.0`, installer Windows dikemas menggunakan **PyInstaller `--onedir --noupx`** dalam arsip `.zip` bersih dengan metadata PE `FileVersionInfo` lengkap dan modul native yang dirampingkan. Karena ini adalah build open-source tanpa sertifikat *code-signing* berbayar, beberapa mesin heuristik agresif di VirusTotal mungkin masih menandai `CarlNX_Installer.exe` (build `v0.5.0` sebelumnya tercatat **Undetected** di **SentinelOne Static ML** dan antivirus besar seperti `BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, serta `ClamAV`).
> Kamu selalu bisa memeriksa atau menjalankan kode sumber Python open-source-nya langsung: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) dan [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.7.0 BETA`) | Ukuran | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.7.0_BETA.zip` *(bundel)* | — | `a14f4d2809394383b99f16e000d314c50d87eaf81ae27063e2f683f519a22d78` |
| `CarlNX_Installer_v0.7.0_win64.zip` *(di dalam bundel)* | `19.16 MiB` | `197cca5e22a486271a4da8b368c6045613cf1d3d7a8af987abb39b34be9d6604` |
| `CarlNX_Installer.exe` *(di dalam ZIP installer)* | `3.33 MB` | `2b0adefa85116c158b04c81cedb73e2d2363edac9e29676e06403526988734cf` |
| `gta_sa.nro` *(di dalam bundel)* | `12.69 MiB` | `906b89bea579de592746ad36ee73f239b4ead4a9baa665d72e130d2f676a779f` |

---

## 🐞 Masalah yang Diketahui
- Sesekali terjadi stutter singkat saat berkendara kencang melintasi San Fierro akibat unggahan tekstur (`textures=`) di Mesa/nouveau (profiling `rq thread:` di `v0.7.0` memastikan kompilasi shader `0 ms/0`) — pengaturan laju unggahan tekstur ditargetkan pada `v0.8.0`.
- Sedikit jeda buffer audio pertama di luar thread utama dan lonjakan `draws=` yang jarang terjadi pada cutscene / pasca-resume sedang dipantau sepanjang siklus stabilisasi `v0.8.x`.

---

## 🛠️ Peta Jalan (Roadmap)

### Aktif & Mendatang
- **`v0.8.0 BETA` (Kontrol, Gyro & Pembekuan Fitur Vanilla)**
  - [x] **Remapping Tombol Kustom**: Pemetaan ulang per mode Jalan Kaki & Kendaraan yang tersimpan di `settings.ini` dengan ikon tombol Switch dinamis
  - [x] **Gyro Aiming Opsional**: Bidikan sensor enam sumbu C11 `libnx` (`HidSixAxisSensorState`, nonaktif secara bawaan) untuk bidikan bebas & senjata berteropong
  - [x] **Pemolesan Inti & GLES Upload Buffer Pool**: Pacing 58–60 FPS terverifikasi di hardware asli, cache beat-header, dan artefak rilis `gta_sa.elf.symbols.txt` untuk `CarlNX-Mods`
  - [ ] **Sinkronisasi Rilis Akhir**: Sinkronisasi source/tag publik & lampiran bundel simbol di GitHub Releases
- **`v0.8.1 BETA` (Fitur Komunitas, Integrasi Installer Mod & QoL)**
  - [ ] **Mission Selector**: Lompat langsung ke misi cerita dari Debug Menu
  - [ ] **Skin Karakter Cutscene / Cerita**: Perluasan Safe Skin Changer dengan model karakter cerita & cutscene khusus (di luar skin pejalan kaki biasa)
  - [ ] **Integrasi Installer `CarlNX-Mods` Opsional**: Hadirkan dukungan opt-in ASI Loader + CLEO5 tersandbox + ModLoader di Installer GUI PC (dipasangkan dengan verifikasi `.symbols.txt`)
  - [ ] **Diagnostik & Hotfix Komunitas**: Rotasi 5 file log, pengurangan peringatan false missing-file, perapian dokumentasi, dan perbaikan pasca-`v0.8.0`
- **`v0.8.2 BETA` (Penyempurnaan Frontend & Penguatan Clean Shutdown)**
  - [ ] **Pemolesan Frontend & Pengaturan**: Penyempurnaan iteratif menu dan konfigurasi tampilan yang aman bagi C++98
  - [ ] **Penguatan Penutupan Audio Thread**: Penutupan audio thread yang bersih saat keluar dan terverifikasi di hardware asli
  - [ ] **Perbaikan Stabilitas Inti**: Peningkatan keandalan memori dan streaming berkelanjutan
- **`v0.9.0 RC` (Release Candidate 1 — Pembekuan Fitur Pra-1.0)**
  - [ ] **Pembekuan Fitur Pra-1.0**: Finalisasi pemolesan frontend/pengaturan dan penguncian perilaku inti menjelang `v1.0.0`
  - [ ] **Uji QA Menyeluruh Cerita & Minigame**: Verifikasi penuh di Switch V1/V2/Lite (standar & OC), radio/Walkman, gyro, dan 100% kompatibilitas save PC v1.0
  - [ ] **Stabilisasi ABI Ekosistem Mod**: Pembekuan baseline simbol/header untuk `CarlNX-Mods` (`CarlNX-ASI.nro`, CLEO5, ModLoader)
- **`v0.9.1 RC` (Release Candidate 2 — Pemolesan Akhir Pra-Stabil)**
  - [ ] **Perbaikan Regresi & Kasus Tepi RC**: Menyelesaikan kendala akhir yang ditemukan selama uji beban `v0.9.0 RC`
  - [ ] **Verifikasi Akhir Installer & Rilis**: Validasi menyeluruh paket vanilla + opsional `CarlNX-Mods` sebelum naik ke versi stabil
- **`v1.0.0 Stable` (Rilis Stabil Pertama & Ekosistem Mod Pendamping)**
  - [ ] **Baseline Vanilla `gta_sa.nro` Stabil**: Port Switch native siap produksi dengan 100% kompatibilitas save PC v1.0
  - [ ] **Rilis Resmi Pendamping `CarlNX-Mods`**: Port native ARM64 tersandbox untuk **CLEO5**, **ModLoader**, dan **Ultimate ASI Loader** (`CarlNX-ASI.nro`) bersama **FuraHan**
- **`v1.0.1` (Dukungan CJK / Multi-Bahasa)**
  - [ ] Dukungan UTF-8/GBK pada `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
- **`v1.2.0` (Gaya Menu PS2)**
  - [ ] Backport selektif yang aman bagi C++98 untuk **Gaya Menu PlayStation 2** + tata letak Display Settings dengan fallback GXT aman
- **Riset Jangka Panjang**
  - [ ] Evaluasi migrasi backend grafis **`deko3d`**, dukungan codec **Opus** untuk User Tracks, & perluasan perkakas `CarlNX-Mods`

<details>
<summary><b>Rilis Selesai (v0.2.0 – v0.7.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Perbaikan crash New Game, boot Switch asli, save atomik 8 slot `sdmc:/`, audio OpenAL Soft + Vorbis, User Tracks `dr_mp3`, kunci Joypad + ikon Switch Kenney, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: HD Rumble `libnx` native, baseline `cdstream` stabil (`pread` + mutex), perbaikan double-free `CAETrackLoader`, keluar bersih ke `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Installer GUI Windows dwi-bahasa (**EN / ID**), **Efek Visual PS2** aset murni opsional, **Menu Debug & Cheat** 2 kolom (`L3 + R3`), indikator darah lock-on NPC 3 segitiga, dukungan lokalisasi GXT terverifikasi, stabilitas stress-test 8+ jam
- [x] **`v0.4.1 BETA`**: Perbaikan kebocoran input Debug Menu, pemisahan kontrol kendaraan `R`/`A` dengan migrasi otomatis, perbaikan prompt Barbershop/Mod Shop/Wager, penembakan senjata berteropong (`ZL` + `ZR`) & perbaikan audio tembak cepat, penyatuan versi `0.4.1` & rotasi `carlnx.prev.log`, splash intro RenderWare native & QR Komunitas 1:1 tajam lewat BYOA TXD patcher, serta installer `--noupx` dengan perbaikan false-report
- [x] **`v0.5.0 BETA`**: Perbaikan jeda interior senyap ~2,8 detik & log nama radio, config OpenAL `alsoft.ini`, seek table `dr_mp3`, deadzone radial 2D & opsi tata letak `MODERN`/`PS2 CLASSIC`, kalibrasi analog `ZL`/`ZR`, dukungan overlay C11 **SaltyNX / Status Monitor** native, serta installer `--onedir` `.zip` dengan metadata PE & payload ramping
- [x] **`v0.6.0 BETA`**: Perombakan Menu Debug/Cheat 2 kolom + Ped Spawner & Safe Skin Changer (`RESTORE CJ`), Mode Walkman (radio jalan kaki) + penguatan skip User Tracks & `GetBeatInfo`, navigasi Layar Sentuh Handheld native + kursor PC tersembunyi, perbaikan heap overrun render-queue `ES2Shader::Select()`, panduan lokal BYO-keys Forwarder NRO-ke-NSP & pembersihan binary lama
- [x] **`v0.7.0 BETA`**: Logging diagnostik non-blocking core 2 + sidik jari HW/emulator + offset crash `__libnx_exception_handler`, pemutaran video intro `pl_mpeg` MIT (0 dropped frames), cache beat-header Lowrider 30.0 FPS + wrapper OpenAL `48000 Hz` + ganti radio non-blocking + readback Galeri Kamera 142–153 ms + filter sleep, input cheat PC `swkbd` native + 17 cheat kendaraan + tab `SPAWNER` (`46` ID terverifikasi), dan installer publik `v0.7.0` (**Tako**, **Jetpack Downgrader**, splash anti-scam)

</details>

---

## 🐛 Pelaporan Bug
Saat membuka issue untuk crash, freeze, atau bug audio, harap sertakan:
1. Versi firmware Switch / Atmosphere, detail kartu microSD, dan profil clock (standar vs OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` (serta `carlnx.prev.log` + laporan crash Atmosphère bila terjadi crash) dan `carlnx_install.log` dari `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Komunitas, Dukungan & Kredit

Kami menyambut **Beta Tester di hardware asli** serta **Developer C++ / Homebrew Switch**! Silakan baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Grup WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Saluran WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Donasi Opsional (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — mendukung pembayaran **Indonesia & Internasional** (Kartu, QRIS, e-wallet) *(100% sukarela — CarlNX akan selalu sepenuhnya gratis dan open-source)*

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi C++ upstream yang cocok untuk GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Toolchain homebrew Nintendo Switch
- **OpenAL Soft** — Backend pemutaran audio
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Dekoder MPEG-1/MP2 single-header berlisensi MIT untuk video intro boot
- **[MasaGratoR](https://github.com/masagrator)** — Protokol SaltyNX & Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon tombol input Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 single-header untuk User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Downgrader PC v1.0 open-source berbasis patch yang direkomendasikan di dalam installer (tautan eksternal, tidak dibundel)
- **Aset Opsional Efek Visual PS2** (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — *[TODO: tambahkan 4 judul mod asli, pembuat, dan tautan sumber yang digunakan pada paket aset opsional]*
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Pengembang utama, port Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Co-developer & pengujian beta (GInput, referensi log diagnostik via `Fura3DXPlus`, port **`CarlNX-Mods`** ARM64 ASI Loader / CLEO5 / ModLoader)
- **Beta Tester & Komunitas** — **Poro**, **Makiii**, **wwwwwe4331**, **Young Fellas**, **multifucctional**, **TwinFauza**, **StevensND** (referensi overlay homebrew SaltyNX), **Maulana Alif Ramadhan** (mod GXT Bahasa Indonesia yang diuji di CarlNX), dan komunitas NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur, debugging akar masalah & bantuan kode)
- **Gemini** — Kontributor AI (debugging, analisis log telemetri, perencanaan rilis & dokumentasi)

---

## 📄 Lisensi

- Lapisan platform Nintendo Switch **CarlNX (Project Ganton)** (`port/linux/`), skrip build, perkakas installer BYOA (`tools/installer/`), dan dokumentasi:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** beserta para kontributornya.

Seluruh kode sumber asli dan perkakas di repositori ini adalah perangkat lunak bebas yang dilisensikan di bawah **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — lihat file [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup dan tidak memberikan hak apa pun atas:
- **Grand Theft Auto: San Andreas**: Seluruh executable game asli, data, audio, dan aset merupakan milik Rockstar Games dan Take-Two Interactive. Tidak ada file game berhak cipta atau ROM yang disertakan di repositori ini — **strictly BYOA**.
- **Pustaka, perkakas & aset pihak ketiga**: Pustaka di `thirdparty/` dan `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, dll.), `devkitPro`/`libnx`, `OpenAL Soft`, ikon input Switch **Kenney** (`CC0`), dan perkakas yang ditautkan secara eksternal (seperti **Jetpack Downgrader**) tetap tunduk pada lisensinya masing-masing.
