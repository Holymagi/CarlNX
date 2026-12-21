<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b>
</p>

<p>
  <b>Port Native Open-Source Nintendo Switch (HorizonOS / ARM64) untuk Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Dibangun dengan C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, dan <code>OpenAL Soft</code> — berbasis dekompilasi <i>matching</i> <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Release-v0.7.0%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.7.0 BETA">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Policy-100%25%20Gratis%20%7C%20BYOA-blue?style=for-the-badge" alt="Gratis & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Gabung%20Komunitas-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Dukung-Tako-FF5E5B?style=for-the-badge" alt="Dukung di Tako">
  </a>
</p>

<p>
  <a href="#-unduh--instalasi">Unduh & Instalasi</a> •
  <a href="#-status-terkini-v070-beta">Status</a> •
  <a href="#-arsitektur--build-dari-source">Build dari Source</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#-pemberitahuan-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#-roadmap">Roadmap</a> •
  <a href="#-komunitas-dukungan--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Penafian, Kebijakan BYOA & Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk CarlNX atau mendistribusikannya di balik *paywall*/*shortlink*.
> - **Ketat BYOA (Bring Your Own Assets):** Tidak ada aset game berhak cipta milik Rockstar Games / Take-Two Interactive, file eksekusi, paket `.nsp`, atau `prod.keys` yang disimpan di repositori ini maupun di GitHub Releases. Anda wajib menyediakan file **GTA: San Andreas PC v1.0** milik Anda sendiri yang diperoleh secara legal.
> - **Cakupan Dukungan:** Bantuan *troubleshooting* hanya diberikan untuk instalasi PC v1.0 bersih yang terverifikasi. Salinan bajakan atau yang dimodifikasi berat bersifat **DWYOR** (*Do With Your Own Risk*).
> - *"NX"* merujuk khusus pada **Nintendo Switch** (nama kode konsol Nintendo) dan tidak berafiliasi dengan pihak lain mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover:** Selalu tahan **`R`** saat membuka game Switch yang terpasang untuk masuk ke Homebrew Menu dengan **akses RAM penuh**. **Applet Mode (Album) TIDAK didukung.**

---

## ✨ Sorotan (`v0.7.0 BETA`)

### Yang Baru di `v0.7.0 BETA`
- **Rombakan Diagnostic Logging & Laporan Crash:** Logger RAM 64 KB non-blocking di core 2 (menghilangkan *hitch* flush SD tiap 10 detik), *fingerprint* perangkat keras/emulator Switch yang aman privasi, audit konfigurasi/path saat *startup*, tangkapan penuh error `stderr`/OpenAL/GL/pool, serta *crash dump* `__libnx_exception_handler` lengkap dengan offset `addr2line` relatif terhadap `.nro` & 32 *breadcrumb*.
- **Pemulihan Video Intro Boot:** Pemutaran MPEG-1/MP2 ringan berbasis MIT [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) (`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`) untuk `movies/Logo.mpg` dan `movies/GTAtitles.mpg` milik pengguna dengan *letterbox* rasio aspek terjaga, *release-latch skip* 150 ms anti-drift (stik analog diabaikan), penutupan bersih saat tombol HOME ditekan, dan *fallback* BYOA satu baris jika file tidak ada (terverifikasi di Switch V2 *stock Handheld clocks* dengan **0 dropped frames**).
- **Penyempurnaan Frame Pacing & Audio:** *Caching* header trek SD untuk minigame Lowrider/ritme (**terkunci di `30.0 FPS`** pada 10 jendela pengujian vs 16–17 FPS sebelumnya; 503.281 pemanggilan / 91 bacaan SD), *retuning* radio non-blocking (**`openal main=0 ms`** vs *stall* 1,3–1,4 detik sebelumnya), wrapper output SDL OpenAL native **`48000 Hz`**, *readback* Camera Gallery satu panggilan secara *in-place* (`142–153 ms`, ~6,5× lebih cepat dibanding *freeze* 1,1 detik), profiling `rq_wait` (membuktikan kompilasi shader `0 ms` saat berkendara/teleport), dan filter delta *sleep/wake* (`>= 10 dtk` dicatat sebagai `[Lifecycle] Suspended`).
- **Keyboard Cheat PC Native & Quick Vehicle Spawner:** Input `swkbd` C11 `libnx` untuk kode cheat resmi PC v1.0 (alphanumeric 1 baris 32 karakter, debounce 250 ms pasca-keyboard, umpan balik `TIMES_CHEATED`, teks ketikan tidak pernah dicatat di log), seluruh **17 cheat kendaraan resmi PC** + pintasan Jetpack (perbaikan Monster `556`, Hotring A/B `502`/`503`, dan Tanker + trailer via `CCheat::TankerCheat()`), serta tab **`SPAWNER`** baru di Debug Menu (`46` ID terverifikasi `ModelIds.h` mencakup Motor termasuk BMX, Mobil Populer termasuk Patriot, dan Pesawat/Kapal).
- **Installer GUI PC Publik (`v0.7.0`):** Pembaruan paket Windows `--onedir` `.zip` (`19.16 MiB`), tautan donasi **Tako** (Indonesia & Internasional), penggantian tautan downgrader lama yang mati dengan [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) berbasis patch yang *open-source* (mendukung versi resmi 1.01, 2.0 DVD, Steam, & Rockstar Games Launcher), serta pembaruan pemberitahuan anti-scam pada `splash_nvidia_qr.jpeg`.

### Fondasi Teruji (dari `v0.6.0 BETA` dan sebelumnya)
- **Menu Debug, Cheat & Skin Changer 2 Kolom (`L3 + R3`)** dengan pratinjau dunia/skin langsung, cakupan `CCheat` berkategori, **Ped Spawner & Safe Player Skin Changer** (`RESTORE CJ`), serta penyimpanan preferensi `settings.ini`.
- **Radio Jalan Kaki ("Walkman Mode") & Penguatan User Tracks** lewat tab **`AUDIO`** tanpa mengalokasikan sumber OpenAL tambahan, *carryover* stasiun saat naik/turun kendaraan (`RS_POLICE_BAND` fallback), pengaman *rapid-skip*, dan perbaikan crash/batas FPS `GetBeatInfo`.
- **Navigasi Layar Sentuh Handheld Native** (`hidGetTouchScreenStates()`) untuk menu Pause/Utama, Peta Pause (geser pan, cubit 2 jari zoom, tekan lama untuk *waypoint*), Debug Menu, dan lewati intro — sepenuhnya nonaktif saat *gameplay* normal maupun mode Docked, dengan kursor mouse PC disembunyikan.
- **Render Queue, Audio & Telemetri yang Diperkuat:** Perbaikan *heap overrun* `ES2Shader::Select()` (reservasi 2.048 byte + pertumbuhan dinamis), perbaikan audio interior bisu, *deadzone* radial 2D + pilihan tata letak `MODERN`/`PS2 CLASSIC`, telemetri C11 native **SaltyNX / Status Monitor**, HD Rumble, ikon Switch **Kenney CC0**, serta panduan lokal BYO-keys NRO-to-NSP Forwarder ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Status Terkini (`v0.7.0 BETA`)

| Komponen | Status | Detail |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot bersih lewat Title Takeover; auto-scale **720p Handheld / 1080p Docked**; splash intro RenderWare native |
| **Video Intro (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Pemutaran native via MIT `pl_mpeg` (0 dropped frames di Switch V2 *stock clocks*; *fallback* BYOA jika tidak ada) |
| **In-Game / Free Roam & Minigame** | ✅ | `cdstream` stabil (`pread` + mutex); *render-queue overrun* tuntas; **58–60 FPS** (OC ringan) / **rata-rata 46–52 FPS** (stock); minigame Lowrider terkunci **30.0 FPS**; Camera Gallery **142–153 ms** |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** dari folder `audio/` PC v1.0; output native **`48000 Hz`**; *retuning* radio non-blocking (`openal main=0 ms`) & *stall* interior bisu tuntas |
| **Walkman Mode (Radio Jalan Kaki)** | ✅ | Memakai ulang stream radio native saat jalan kaki (tab `AUDIO` di Debug Menu), *yield* ambiens interior, *carryover* kendaraan & simpan `settings.ini` |
| **User Track Player** | ✅ | `.mp3` (`dr_mp3` + seek table), `.ogg`, `.wav` di `user/User Tracks/`; pengaman *rapid skip* & perbaikan FPS/crash `GetBeatInfo` |
| **Layar Sentuh Handheld** | ✅ | Touch C11 `libnx` native untuk menu Pause/Utama, Peta (pan/pinch/waypoint) & Debug Menu; kursor PC disembunyikan; nonaktif saat *gameplay* & Docked |
| **Menu Debug, Cheat, Skin & Spawner** | ✅ | Tekan **`L3 + R3`** — overlay 2 kolom, input cheat PC `swkbd` native, 17 cheat kendaraan + Jetpack, **Quick Spawner** (`46` ID terverifikasi), **Ped Spawner & Safe Skin Changer** (`RESTORE CJ`) |
| **Save / Load & Overwrite** | ✅ | Save atomik `sdmc:/` — semua **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` (100% kompatibel PC v1.0) |
| **Kontrol, Pertarungan & Rumble** | ✅ | *Deadzone* radial 2D, pilihan **`MODERN` / `PS2 CLASSIC`**, analog `ZL`/`ZR` terkalibrasi, HD Rumble, ikon Switch & senjata *scoped* |
| **SaltyNX / Status Monitor** | ✅ | FPS & resolusi (`720p`/`1080p`) langsung di Status Monitor / Ultrahand dari `gta_sa.nro` (memerlukan SaltyNX ≥ 0.7.0) |
| **Diagnostic Logger & Crash Reports** | ✅ | Logger 64 KB non-blocking core 2 (`user/carlnx.log` / `carlnx.prev.log`), *fingerprint* HW/emulator, filter *sleep* & offset `addr2line` `__libnx_exception_handler` |
| **Installer GUI PC (`v0.7.0`)** | ✅ | Dwibahasa **EN / ID** Windows `--onedir` `.zip` (`19.16 MiB`), metadata PE, cek PC v1.0 & 16 stream (`>= 2.4 GB`), **Tako**, **Jetpack Downgrader**, patcher `loadscs.txd` anti-scam |
| **Efek Visual PS2** | ✅ | Paket aset murni opsional (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — tanpa penurunan FPS |
| **Mod Manual & GXT** | ✅ | Mendukung mod penggantian file langsung (`gta3.img`, tekstur, data, `.gxt`) |
| **CLEO & ModLoader (`.asi`)** | ❌ | Belum didukung di Switch (**CLEO `.cs`** ditargetkan untuk **`v1.0.0-RC1`** setelah *vanilla feature freeze* `v0.8.0`; ModLoader riset jangka panjang) |

---

## 🚀 Unduh & Instalasi

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File game asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`, `>= 2.4 GB`)
  - *Punya salinan PC resmi versi 1.01, 2.0 DVD, Steam, atau Rockstar Games Launcher?* Gunakan [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) berbasis patch yang *open-source* (tautan juga tersedia di dalam installer).
- **Penyimpanan Disarankan:** **microSD berperingkat A2** dengan format **FAT32** untuk kecepatan *streaming* baca acak dan stabilitas HorizonOS terbaik
- *(Opsional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand untuk telemetri FPS & resolusi langsung (bekerja langsung dari `gta_sa.nro`)
- Rilis resmi hanya mendistribusikan **`.nro`** (bebas versi firmware, tanpa kunci keygen). Jika ingin pintasan di HOME Menu, ikuti panduan lokal bawa-kunci-sendiri di [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Opsi 1: Installer GUI PC (Disarankan — Windows)
1. Unduh **`CarlNX_v0.7.0_BETA.zip`** dari [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) lalu ekstrak. Paket ini sudah berisi **`gta_sa.nro`** dan **`CarlNX_Installer_v0.7.0_win64.zip`**.
   - Ekstrak juga **`CarlNX_Installer_v0.7.0_win64.zip`** dan pastikan folder `_internal/` tetap berada satu folder dengan `CarlNX_Installer.exe` (jangan pindahkan `.exe` sendirian).
   - *Upgrade dari build CarlNX lama?* Cukup timpa `sdmc:/switch/CarlNX/gta_sa.nro` dengan `gta_sa.nro` terbaru; tidak perlu instal ulang penuh.
2. Jalankan **`CarlNX_Installer.exe`** (mendukung pergantian bahasa **EN / ID** langsung; otomatis mendeteksi `gta_sa.nro` jika diletakkan di sebelah folder atau di `switch/CarlNX/`).
3. Pilih folder asli **GTA: San Andreas PC v1.0** Anda dan folder tujuan SD Switch (`sdmc:/switch/CarlNX/`).
   - *Catatan:* Installer otomatis mem-patch salinan `models/txd/loadscs.txd` di kartu SD Anda dengan watermark intro CarlNX, pemberitahuan anti-scam, dan QR Komunitas 1:1 (file PC asli Anda tidak pernah diubah).
4. *(Opsional)* Aktifkan **Efek Visual PS2** dan/atau pilih folder **MP3 User Tracks** Anda.
5. Pastikan `sdmc:/switch/CarlNX/gta_sa.nro` sudah terpasang, lalu jalankan **CarlNX** melalui **Title Takeover**!

<details>
<summary><b>Opsi 2: Struktur Folder Manual (Klik untuk membuka)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Biner homebrew CarlNX
├── anim/                    # [Wajib] Dari PC v1.0
├── audio/                   # [Wajib] CONFIG, SFX, streams dari PC v1.0
├── data/                    # [Wajib] Dari PC v1.0
├── models/                  # [Wajib] Dari PC v1.0
├── movies/                  # [Opsional] Logo.mpg & GTAtitles.mpg dari PC v1.0 (pemutaran pl_mpeg native)
├── text/                    # [Wajib] Dari PC v1.0 (mod bahasa GXT diletakkan di sini)
└── user/
    ├── User Tracks/         # Musik kustom .mp3 / .ogg / .wav
    ├── alsoft.ini           # Konfigurasi OpenAL Soft (dibuat otomatis)
    ├── settings.ini         # Dibuat otomatis (Kontrol, Deadzone, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Log diagnostik runtime non-blocking (rotasi ke carlnx.prev.log)
    ├── carlnx_install.log   # Dibuat oleh CarlNX Installer
    └── GTASAsf1..8.b        # Slot savegame (kompatibel PC v1.0)
```

</details>

### Kontrol Cepat
- **`L3 + R3`**: Buka / Tutup **Menu Debug, Cheat, Skin, Walkman (`AUDIO`) & Quick Spawner (`SPAWNER`)** 2 kolom
  - Di tab **`PLAYER`**: Pilih **`Enter PC Cheat Code (Keyboard)`** untuk mengetik kode cheat resmi PC v1.0 lewat keyboard Switch native (`swkbd`)
- **Layar Sentuh Handheld**: Ketuk menu Pause/Utama & slider; geser untuk pan, cubit 2 jari untuk zoom, dan tekan lama untuk *waypoint* di Peta; ketuk tab/item & geser untuk gulir di Debug Menu
- **Options → Controller Setup**: Ganti antara tata letak **`MODERN`** dan **`PS2 CLASSIC`** serta atur **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Bidik / Lock-On (dengan indikator darah NPC 3 segitiga) & Tembak *(Jalan Kaki, termasuk senjata scoped)*; Rem/Mundur & Gas Analog *(Kendaraan)*
- **`L` / `R` / `A` (Kendaraan)**: Lihat Kiri (`L`), Lihat Kanan (`R`), Lihat Belakang (`L + R`), Rem Tangan (`A`)

---

## 🏗️ Arsitektur & Build dari Source

CarlNX menjaga kompatibilitas desktop *upstream* sambil mengisolasi kode Nintendo Switch (`#ifdef __SWITCH__`) ke lapisan platform yang bersih:
- **Engine & Inti Game (`src/Game/`)**: Dikompilasi ketat di `-std=gnu++98` (mengikuti `sa_modern`), termasuk `CarlNXDebugMenu`, `CarlNXWalkman`, dan `CarlNXTouch`.
- **Isolasi C11 HorizonOS (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`)**: Mengisolasi header `libnx`, kueri *fingerprint* sistem/perangkat keras, *crash dump* `__libnx_exception_handler`, keyboard cheat PC `swkbd` (`PortSwitchShowCheatKeyboard()`), wrapper `SDL_OpenAudioDevice` `48000 Hz`, HD Rumble `HidVibrationDeviceHandle`, polling layar sentuh `hidGetTouchScreenStates()`, serta telemetri IPC/shared-memory SaltyNX di balik hook `extern "C"` untuk menghindari konflik ABI C++98/C11.
- **Grafis, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR dengan reservasi *uniform queue* yang diperkuat & pertumbuhan dinamis), `cdstream` asinkron `pread` + mutex, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` User Tracks, dan MIT `pl_mpeg` (`port/linux/movie/`) untuk pemutaran video intro.
- **Perkakas BYOA Open-Source (`tools/installer/`)**: Installer Python (`CustomTkinter` + `Pillow`) `--onedir` yang dapat diaudit terbuka (`build_public.ps1`, `version_info.txt`, `v0.7.0`, tautan Tako & Jetpack Downgrader) serta patcher splash `.txd` RenderWare (`carlnx_txd_patcher.py`).

### Cross-Compile `.nro` dengan devkitPro (`devkitA64`)
Pasang **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), lalu jalankan:

```bash
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON \
  -DGTASA_NRO_VERSION=0.7.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Biner keluaran: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk gaya kode, alur branch, dan panduan PR.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod penggantian file manual berfungsi?**
  **Ya.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, penyesuaian data, dan paket bahasa `.gxt` kustom berfungsi bila diterapkan langsung ke file PC v1.0 Anda sebelum disalin ke Switch. *(Instalasi dengan mod berat bersifat DWYOR dan umumnya berjalan di kisaran 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) sudah didukung?**
  **Belum.** Plugin `.asi` dikompilasi untuk Windows x86, sehingga dukungan native Switch memerlukan porting ARM64 khusus — dukungan **CLEO `.cs`** native dijadwalkan untuk **`v1.0.0-RC1`** (dibangun di atas *baseline* vanilla `v0.8.0` yang sudah beku bersama **FuraHan**), sementara ModLoader masuk riset jangka panjang.

---

## 🛡️ Pemberitahuan Antivirus & Checksum SHA-256

> [!NOTE]
> **Info False-Positive `CarlNX_Installer`:** Mulai `v0.5.0`, installer Windows dikemas menggunakan **PyInstaller `--onedir --noupx`** di dalam arsip `.zip` bersih dengan metadata PE `FileVersionInfo` lengkap dan modul native yang dipangkas. Karena merupakan build *open-source* tanpa sertifikat *code-signing* berbayar, beberapa mesin heuristik agresif di VirusTotal mungkin masih menandai `CarlNX_Installer.exe` (build `v0.5.0` sebelumnya tercatat **Undetected** pada **SentinelOne Static ML** serta antivirus utama seperti `BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, dan `ClamAV`).
> Anda selalu dapat memeriksa atau menjalankan kode sumber Python-nya secara langsung: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) dan [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.7.0 BETA`) | Ukuran | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.7.0_BETA.zip` *(bundel)* | — | `a14f4d2809394383b99f16e000d314c50d87eaf81ae27063e2f683f519a22d78` |
| `CarlNX_Installer_v0.7.0_win64.zip` *(di dalam bundel)* | `19.16 MiB` | `197cca5e22a486271a4da8b368c6045613cf1d3d7a8af987abb39b34be9d6604` |
| `CarlNX_Installer.exe` *(di dalam ZIP installer)* | `3.33 MB` | `2b0adefa85116c158b04c81cedb73e2d2363edac9e29676e06403526988734cf` |
| `gta_sa.nro` *(di dalam bundel)* | `12.69 MiB` | `906b89bea579de592746ad36ee73f239b4ead4a9baa665d72e130d2f676a779f` |

---

## 🐞 Masalah yang Diketahui
- Sesekali muncul *hitch* singkat saat berkendara cepat melintasi San Fierro akibat unggahan tekstur (`textures=`) di Mesa/nouveau (profiling `rq thread:` di `v0.7.0` mengonfirmasi kompilasi shader `0 ms/0`) — *texture-upload pacing* ditargetkan untuk `v0.8.0`.
- Sedikit jeda *first-buffer* audio *off-thread* dan lonjakan `draws=` langka saat *cutscene* / pasca-resume sedang dipantau untuk `v0.8.0`.

---

## 🛠️ Roadmap

### Aktif & Mendatang
- **`v0.8.0 BETA RC` (Kontrol & Vanilla Feature Freeze)**
  - [ ] **PR #1 — Custom Button Remapping**: Pemetaan ulang tombol per mode Jalan Kaki & Kendaraan yang tersimpan di `settings.ini` dengan ikon Switch dinamis
  - [ ] **PR #2 — Opsional Gyro Aiming**: Bidik sensor enam sumbu C11 `libnx` (`HidSixAxisSensorState`, default OFF) untuk bidik bebas & senjata *scoped*
  - [ ] **PR #3 — Sapu Bersih Misi Cerita & Poles**: Stabilisasi alur misi cerita/minigame vanilla, *texture-upload pacing* / polesan audio minor, dan pembekuan kompatibilitas save 100% PC v1.0
- **`v1.0.0-RC1` → `v1.0.0 Stable` (Integrasi CLEO & Release Candidate)**
  - [ ] **Dukungan Native ARM64 CLEO `.cs`**: Dibangun bersih di atas *baseline* vanilla `v0.8.0` yang beku bersama **FuraHan**, lengkap dengan log error CLEO, *crash breadcrumb*, dan sakelar isolasi vanilla/mod
- **`v1.0.1` (Dukungan CJK / Multi-Bahasa)**
  - [ ] Dukungan UTF-8/GBK di `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
- **`v1.2.0` (Gaya Menu PS2)**
  - [ ] Backport selektif aman C++98 untuk **PlayStation 2 Menu Style** + tata letak Display Settings dengan *fallback* GXT aman
- **Riset Jangka Panjang**
  - [ ] Evaluasi migrasi backend grafis **`deko3d`**, dukungan codec **Opus** User Tracks, & porting ModLoader

<details>
<summary><b>Rilis Selesai (v0.2.0 – v0.7.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Perbaikan crash New Game, boot Switch asli, save atomik 8 slot `sdmc:/`, audio OpenAL Soft + Vorbis, `dr_mp3` User Tracks, kunci Joypad + ikon Switch Kenney, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: HD Rumble `libnx` native, baseline `cdstream` (`pread` + mutex) stabil, perbaikan *double-free* `CAETrackLoader`, keluar bersih ke `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Installer GUI Windows dwibahasa (**EN / ID**), paket aset murni opsional **Efek Visual PS2**, **Menu Debug & Cheat** 2 kolom (`L3 + R3`), indikator darah NPC lock-on 3 segitiga, dukungan lokalisasi GXT terverifikasi, stabilitas uji ketahanan 8+ jam
- [x] **`v0.4.1 BETA`**: Perbaikan *input bleed* Debug Menu, pemisahan kontrol kendaraan `R`/`A` dengan migrasi otomatis, perbaikan prompt Barbershop/Mod Shop/Wager, tembak senjata *scoped* (`ZL` + `ZR`) & perbaikan audio *quick-fire*, versi terpadu `0.4.1` & rotasi `carlnx.prev.log`, splash intro RenderWare native & QR Komunitas 1:1 tajam lewat BYOA TXD patcher, dan installer `--noupx` dengan perbaikan laporan palsu
- [x] **`v0.5.0 BETA`**: Perbaikan *stall* interior bisu ~2,8 detik & log nama radio, konfigurasi OpenAL `alsoft.ini`, *seek table* `dr_mp3`, *deadzone* radial 2D & pilihan `MODERN`/`PS2 CLASSIC`, analog `ZL`/`ZR` terkalibrasi, dukungan overlay **SaltyNX / Status Monitor** C11 native, dan installer `--onedir` `.zip` dengan metadata PE & payload ramping
- [x] **`v0.6.0 BETA`**: Rombakan Menu Debug/Cheat 2 kolom + Ped Spawner & Safe Skin Changer (`RESTORE CJ`), Walkman Mode (radio jalan kaki) + penguatan skip User Tracks & `GetBeatInfo`, navigasi layar sentuh Handheld native + kursor PC tersembunyi, perbaikan *render-queue heap overrun* `ES2Shader::Select()`, panduan lokal BYO-keys NRO-to-NSP Forwarder & pembersihan biner lama
- [x] **`v0.7.0 BETA`**: Diagnostic logging non-blocking core 2 + *fingerprint* HW/emulator + offset crash `__libnx_exception_handler`, pemutaran video intro MIT `pl_mpeg` (0 dropped frames), *cache* header beat Lowrider 30.0 FPS + wrapper OpenAL `48000 Hz` + *retuning* radio non-blocking + *readback* Camera Gallery 142–153 ms + filter *sleep*, input cheat PC `swkbd` native + 17 cheat kendaraan + tab `SPAWNER` (`46` ID terverifikasi), dan installer publik `v0.7.0` (**Tako**, **Jetpack Downgrader**, splash anti-scam)

</details>

---

## 🐛 Pelaporan Bug
Saat membuka *issue* untuk crash, *freeze*, atau bug audio, mohon sertakan:
1. Versi firmware Switch / Atmosphere, detail kartu microSD, dan profil *clock* (stock vs. OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` Anda (serta `carlnx.prev.log` + laporan crash Atmosphère jika terjadi crash) dan `carlnx_install.log` dari `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Komunitas, Dukungan & Kredit

Kami menyambut **Beta Tester perangkat keras asli** dan **Pengembang C++ / Switch Homebrew**! Mohon baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Grup WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Saluran WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Donasi Opsional (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — mendukung pembayaran **Indonesia & Internasional** (Kartu, QRIS, e-wallet) *(100% opsional — CarlNX akan selalu gratis sepenuhnya dan open-source)*

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi C++ *matching* *upstream* untuk GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Toolchain homebrew Nintendo Switch
- **OpenAL Soft** — Backend pemutaran audio
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Dekoder MPEG-1/MP2 *single-header* berlisensi MIT untuk video intro boot
- **[MasaGratoR](https://github.com/masagrator)** — Protokol SaltyNX & Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon prompt input Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 *single-header* untuk User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Downgrader PC v1.0 berbasis patch yang *open-source* dan direkomendasikan di dalam installer (tautan eksternal, tidak dibundel)
- **Aset Opsional Efek Visual PS2** (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — *[TODO: tambahkan 4 judul mod, nama kreator, dan tautan sumber asli yang dipakai di paket aset opsional Anda]*
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Pengembang utama, port Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Kontributor & pengujian beta (GInput, referensi diagnostic logging via `Fura3DXPlus`, riset CLEO/ModLoader)
- **Beta Tester & Komunitas** — **Poro**, **multifucctional**, **TwinFauza**, **StevensND** (referensi overlay homebrew SaltyNX), **Maulana Alif Ramadhan** (mod GXT Bahasa Indonesia yang diuji di CarlNX), serta komunitas NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur, *root-cause debugging* & bantuan kode)
- **Gemini** — Kontributor AI (debugging, analisis log telemetri, perencanaan rilis & dokumentasi)

---

## 📄 Lisensi

- **CarlNX (Project Ganton)** lapisan platform Nintendo Switch (`port/linux/`), skrip build, perkakas installer BYOA (`tools/installer/`), dan dokumentasi:
  **Hak Cipta © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** beserta para kontributornya.

Seluruh kode sumber asli dan perkakas di repositori ini adalah perangkat lunak bebas berlisensi **GNU General Public License v3.0 atau lebih baru (`GPL-3.0-or-later`)** — lihat file [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup dan tidak memberikan hak atas:
- **Grand Theft Auto: San Andreas**: Seluruh file eksekusi, data, audio, dan aset game asli merupakan milik Rockstar Games dan Take-Two Interactive. Tidak ada file game berhak cipta atau ROM yang disertakan di repositori ini — **ketat BYOA**.
- **Pustaka, perkakas & aset pihak ketiga**: Pustaka di `thirdparty/` dan `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, dll.), `devkitPro`/`libnx`, `OpenAL Soft`, ikon input Switch **Kenney** (`CC0`), serta perkakas tautan eksternal (seperti **Jetpack Downgrader**) tetap tunduk pada lisensinya masing-masing.
