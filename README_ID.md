<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="Logo CarlNX" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b> • <a href="README_ZH.md">🇨🇳 中文</a> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>Port Native Open-Source Nintendo Switch (HorizonOS / ARM64) untuk Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Dibangun dengan C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, dan <code>OpenAL Soft</code> — berbasis dekompilasi <i>matching</i> <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Rilis-v0.8.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.8.1 BETA">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/Updater%20OTA-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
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
    <img src="https://img.shields.io/badge/Dukung-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Dukung di Tako">
  </a>
</p>

<p>
  <a href="#-unduh--instalasi">Unduh & Instalasi</a> •
  <a href="#-status-terkini-v080-beta">Status</a> •
  <a href="#-arsitektur--kompilasi-dari-source">Kompilasi</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#-info-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#-peta-jalan-roadmap">Roadmap</a> •
  <a href="#-komunitas-dukungan--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Penafian (Disclaimer), Kebijakan BYOA & Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk mendapatkan CarlNX atau menyebarkannya di balik *paywall* / *shortlink*.
> - **Sepenuhnya BYOA (Bring Your Own Assets):** Tidak ada satu pun aset game berhak cipta milik Rockstar Games / Take-Two Interactive, file eksekutabel, paket `.nsp`, atau `prod.keys` yang disimpan di repositori ini maupun di GitHub Releases. Anda wajib menyediakan sendiri file **GTA: San Andreas PC v1.0** yang diperoleh secara legal.
> - **Cakupan Dukungan:** Bantuan *troubleshooting* hanya diberikan untuk instalasi PC v1.0 bersih yang terverifikasi. Salinan bajakan atau modifikasi berat sepenuhnya **DWYOR** (*Do With Your Own Risk*).
> - *"NX"* merujuk khusus pada **Nintendo Switch** (nama kode konsol Nintendo) dan tidak berafiliasi dengan grup lain mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover (Full RAM):** Selalu tahan tombol **`R`** saat membuka game Switch apa saja yang terpasang untuk masuk ke Homebrew Menu dengan **akses Full RAM**. **Mode Applet (Album) TIDAK didukung.**

---

## ✨ Sorotan Fitur (`v0.8.1 BETA`)

### Yang Baru di `v0.8.1 BETA`
- **Widescreen 16:9 yang Benar:** HUD, radar, teks menu, dan peta pause mempertahankan bentuk 4:3 dan tidak lagi melebar. `WIDESCREEN` kini aktif secara bawaan; mematikannya mengembalikan tampilan melebar yang lama.
- **Debug Menu Lebih Lengkap (`L3 + R3`):** 101 misi cerita, 31 karakter cerita sebagai skin pemain, interior di dalam game, 35 titik teleport, **Freecam**, dan jam yang mengikuti konsol Anda. `Skip Mission` kini bernama `Cancel Mission`, karena sejak awal misinya memang berakhir gagal.
- **Streaming Lebih Mulus:** Dengan RAM penuh, game bisa memakai hingga 128 MB untuk streaming (sebelumnya 50 MB), dan memori tekstur yang dihapus dipakai ulang. Pool pintu masuk/keluar yang lebih besar tetap memakai format save PC v1.0.
- **Keluar Lebih Cepat & Boot Lebih Aman:** Keluar dari Title Takeover atau forwarder langsung kembali ke HOME Menu dalam waktu kurang dari satu detik. Jika ada file game yang hilang, daftarnya ditampilkan di layar, bukan lagi layar hitam.
- **Dukungan Mod Opsional di Installer PC (EKSPERIMENTAL):** ASI Loader, ModLoader, dan CLEO dari paket terpisah [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods). Nonaktif secara bawaan.
- **Diagnostik:** Lima log terakhir disimpan, dan sesi emulator dikenali dengan lebih andal. Pelaporan overlay SaltyNX kini nonaktif secara bawaan pada instalasi baru.

### Dari `v0.8.0 BETA`
- **Custom Button Remapping:** Pengaturan tombol terpisah untuk Jalan Kaki & Kendaraan pada `MODERN` maupun `PS2 CLASSIC`, diatur langsung di dalam game dengan ikon prompt Switch yang mengikuti tata letak Anda dan tersimpan di `settings.ini`.
- **Gyro Aiming Opsional:** Bidikan gerak untuk bidikan bebas & senjata berteropong (nonaktif secara bawaan), dengan sensitivitas (`50–300%`) dan pembalikan sumbu Y. Berjalan, berkendara, dan lock-on tidak terpengaruh.
- **Texture Upload Buffer Pool:** Memakai ulang buffer unggahan Mesa hingga 64 KB untuk mengurangi *stutter* saat streaming dan perpindahan area.
- **Perbaikan Controller & Siklus Aplikasi:** Controller yang terputus melepas inputnya, game dijeda bila semua controller terputus, serta suspend HOME dan proses keluar ditangani lebih rapi.
- **Perbaikan Skin Changer & Audio:** Mengganti skin saat jongkok tidak lagi menghambat gerakan, dan decoding trek berhenti dengan benar di akhir trek.

### Dari `v0.7.0 BETA`
- **Perombakan Log Diagnostik & Laporan Crash:** Logger RAM 64 KB non-blocking di core 2 (menghilangkan *stutter* flush SD tiap 10 detik), sidik jari perangkat keras/emulator yang aman privasi, audit konfigurasi/path saat boot, tangkapan penuh error `stderr`/OpenAL/GL/pool, serta crash dump `__libnx_exception_handler` dengan offset `addr2line` relatif `.nro` & 32 *breadcrumb*.
- **Pemulihan Video Intro Boot:** Pemutaran MPEG-1/MP2 ringan berbasis MIT [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) (`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`) untuk file `movies/Logo.mpg` dan `movies/GTAtitles.mpg` milik pengguna dengan rasio aspek terjaga, tombol lewati *release-latch* 150 ms anti-*drift* (stik analog diabaikan), penutupan bersih saat keluar lewat HOME, serta fallback BYOA satu baris bila file tidak ada (teruji di Switch V2 clock Handheld bawaan dengan **0 frame drop**).
- **Peningkatan Frame Pacing & Audio:** Caching header trek SD untuk minigame Lowrider/ritme (**terkunci `30.0 FPS`** di 10 jendela pengujian vs 16–17 FPS sebelumnya; 503.281 panggilan / 91 bacaan SD), pergantian stasiun radio non-blocking (**`openal main=0 ms`** vs jeda 1,3–1,4 detik sebelumnya), wrapper output SDL OpenAL **`48000 Hz`** native Switch, pembacaan Camera Gallery langsung satu panggilan (`142–153 ms`, ~6,5× lebih cepat dibanding *freeze* 1,1 detik), profiling `rq_wait` (membuktikan kompilasi shader `0 ms` saat berkendara/teleport), dan filter delta tidur/bangun (`>= 10 s` dicatat sebagai `[Lifecycle] Suspended`).
- **Keyboard Cheat PC Native & Quick Vehicle Spawner:** Input keyboard native C11 `libnx` `swkbd` untuk kode cheat resmi PC v1.0 (32 karakter alfanumerik satu baris, debounce 250 ms pasca-keyboard, umpan balik `TIMES_CHEATED`, teks ketikan tidak pernah dicatat di log), seluruh **17 cheat kendaraan resmi PC** + pintasan Jetpack (perbaikan Monster `556`, Hotring A/B `502`/`503`, dan Tanker + trailer via `CCheat::TankerCheat()`), serta tab baru **`SPAWNER`** di Debug Menu (`46` ID `ModelIds.h` terverifikasi mencakup Motor termasuk BMX, Mobil Populer termasuk Patriot, serta Pesawat/Perahu).
- **Installer GUI PC Publik (`v0.7.0`):** Paket Windows `--onedir` `.zip` (`15.61 MiB`) terbaru, tautan donasi **Tako** (Indonesia & Internasional: Kartu, QRIS, e-wallet), penggantian tautan downgrader lama yang mati dengan [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) berbasis *patch* open-source (untuk versi legal 1.01, 2.0 DVD, Steam, Rockstar Games Launcher), serta peringatan anti-scam terbaru pada `splash_nvidia_qr.jpeg`.

### Hub Pendamping & Fondasi Teruji
- **Update OTA Tanpa PC ([`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)):** Hub launcher homebrew Switch bergaya PS4 + *auto-updater* open-source terverifikasi SHA-256 untuk rilisan Project Ganton. Perbarui `gta_sa.nro` langsung lewat Wi-Fi dengan *atomic swap* & *rollback* otomatis — sepenuhnya BYOA (tidak pernah menyentuh aset game maupun save data).
- **Debug, Cheat & Skin Changer 2 Kolom (`L3 + R3`)** dengan pratinjau dunia/skin langsung, cakupan `CCheat` berkategori, **Ped Spawner & Safe Player Skin Changer** (`RESTORE CJ`), serta penyimpanan ke `settings.ini`.
- **Radio Jalan Kaki ("Walkman Mode") & Penguatan User Tracks** lewat tab **`AUDIO`** tanpa menambah sumber OpenAL, lengkap dengan *carryover* kendaraan (fallback `RS_POLICE_BAND`), pengaman *rapid-skip*, serta perbaikan crash/FPS cap `GetBeatInfo`.
- **Navigasi Layar Sentuh Handheld Native** (`hidGetTouchScreenStates()`) untuk menu Pause/Utama, Peta Pause (geser pan, cubit 2 jari zoom, tahan lama pasang waypoint), Debug Menu, dan lewati intro — diabaikan saat gameplay normal & mode Docked, dengan kursor mouse PC disembunyikan.
- **Render Queue, Audio & Telemetri Diperkuat:** Perbaikan *heap overrun* `ES2Shader::Select()` (reservasi 2.048 byte + pertumbuhan dinamis), perbaikan audio interior hening, deadzone radial 2D + pilihan tata letak `MODERN`/`PS2 CLASSIC`, telemetri native C11 **SaltyNX / Status Monitor**, HD Rumble, ikon Switch **Kenney CC0**, serta panduan forwarder NRO-ke-NSP lokal dengan kunci sendiri ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Status Terkini (`v0.8.1 BETA`)

| Komponen | Status | Keterangan |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot bersih via Title Takeover; skala otomatis **720p Handheld / 1080p Docked**; bentuk HUD, menu, dan peta terjaga di 16:9; splash intro RenderWare native |
| **Video Intro (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Pemutaran native via `pl_mpeg` MIT (0 frame drop di clock bawaan Switch V2; fallback BYOA jika tidak ada) |
| **In-Game / Free Roam & Minigame** | ✅ | `cdstream` stabil (`pread` + mutex); render-queue aman; **58–60 FPS** (OC ringan) / **rata-rata 46–52 FPS** (bawaan); Lowrider terkunci **30.0 FPS**; Camera Gallery **142–153 ms** |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** dari `audio/` PC v1.0; output native **`48000 Hz`**; pergantian radio non-blocking (`openal main=0 ms`) & jeda interior hening teratasi |
| **Walkman Mode (Radio Jalan Kaki)** | ✅ | Memakai ulang stream radio native saat berjalan kaki (tab `AUDIO` di Debug Menu), mengalah pada suasana interior, *carryover* kendaraan & tersimpan di `settings.ini` |
| **User Track Player** | ✅ | Mendukung `.mp3` (`dr_mp3` + seek table), `.ogg`, `.wav` di `user/User Tracks/`; pengaman skip cepat & perbaikan crash/FPS `GetBeatInfo` |
| **Layar Sentuh Handheld** | ✅ | Sentuhan native C11 `libnx` untuk menu Pause/Utama, Peta (geser/cubit/waypoint) & Debug Menu; kursor PC tersembunyi; nonaktif saat gameplay & Docked |
| **Menu Debug, Cheat, Skin & Spawner** | ✅ | Tekan **`L3 + R3`** — overlay 2 kolom, input cheat PC via `swkbd`, 17 cheat kendaraan + Jetpack, **Quick Spawner** (`46` ID terverifikasi), **Ped Spawner & Safe Skin Changer** (`RESTORE CJ`), **Mission Selector** (101), karakter cerita (31), **Interior**, 35 titik teleport & **Freecam** |
| **Save / Load & Timpa Save** | ✅ | Penyimpanan atomik `sdmc:/` — seluruh **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` (100% kompatibel PC v1.0) |
| **Kontrol, Pertarungan & Rumble** | ✅ | Deadzone radial 2D, pilihan **`MODERN` / `PS2 CLASSIC`**, analog `ZL`/`ZR` terkalibrasi, HD Rumble, ikon Switch & senjata berteropong, remapping tombol per mode & gyro aiming opsional |
| **SaltyNX / Status Monitor** | ✅ | FPS & resolusi langsung (`720p`/`1080p`) di Status Monitor / Ultrahand dari `gta_sa.nro` (butuh SaltyNX ≥ 0.7.0 dan `SaltyNXOverlay=1` di `settings.ini`; nonaktif secara bawaan sejak `v0.8.1`) |
| **Logger Diagnostik & Crash Report** | ✅ | Logger non-blocking 64 KB di core 2 (`user/carlnx.log` / `carlnx.prev.log`, lima log disimpan), sidik jari HW/emulator, filter sleep & offset `addr2line` `__libnx_exception_handler` |
| **Installer GUI PC (`v0.8.1`)** | ✅ | Windows dwibahasa **EN / ID** `--onedir` `.zip` (`19.08 MiB`), metadata PE, cek PC v1.0 & 16 stream (`>= 2.4 GB`), **Tako**, **Jetpack Downgrader**, patcher anti-scam `loadscs.txd`, instalasi `CarlNX-Mods` opsional |
| **Auto-Updater OTA (`GantonLauncher`)** | ✅ | Hub Switch pendamping ([`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)) untuk pembaruan `.nro` terverifikasi SHA-256 langsung via Wi-Fi tanpa PC |
| **Efek Visual PS2** | ✅ | Paket aset murni opsional (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — tanpa penurunan FPS |
| **Mod Manual & GXT** | ✅ | Mod penggantian file langsung (`gta3.img`, tekstur, data, paket bahasa `.gxt`) didukung |
| **CLEO & ModLoader (`CarlNX-Mods`)** | 🧪 | **EKSPERIMENTAL**, opsional, nonaktif secara bawaan. Paket terpisah [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) (ASI Loader `CarlNX-ASI.nro`, `CLEO5` ARM64 ter-sandbox & `ModLoader` bersama **FuraHan**) yang bisa dipasang oleh installer PC; `gta_sa.nro` vanilla tetap bersih |

---

## 🚀 Unduh & Instalasi

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File game asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`, `>= 2.4 GB`)
  - *Punya salinan resmi PC v1.01, 2.0 DVD, Steam, atau Rockstar Games Launcher?* Gunakan [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) berbasis *patch* open-source (tautannya juga tersedia di dalam installer).
- **Penyimpanan Disarankan:** **microSD berkelas A2** berformat **FAT32** demi kecepatan *streaming* acak terbaik dan stabilitas HorizonOS
- *(Opsional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand untuk telemetri FPS & resolusi langsung (atur `SaltyNXOverlay=1` di `settings.ini`)
- Rilis resmi hanya mendistribusikan **`.nro`** (bebas ketergantungan firmware & tanpa *keygen lock*). Jika menginginkan pintasan di HOME Menu, ikuti panduan lokal dengan kunci sendiri di [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Opsi 1: Installer GUI PC (Disarankan untuk Instalasi Pertama — Windows)
1. Unduh **`CarlNX_v0.8.1_BETA.zip`** dari [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) lalu ekstrak. Di dalamnya terdapat **`gta_sa.nro`**, **`gta_sa.elf.symbols.txt`** (hanya diperlukan untuk mod), dan **`CarlNX_Installer_v0.8.1_win64.zip`**.
   - Ekstrak juga **`CarlNX_Installer_v0.8.1_win64.zip`** dan biarkan folder `_internal/` tetap berada satu folder dengan `CarlNX_Installer.exe` (jangan pindahkan file `.exe` sendirian).
   - *Ingin memperbarui dari versi CarlNX lama?* Cukup timpa `sdmc:/switch/CarlNX/gta_sa.nro` dengan `gta_sa.nro` terbaru (atau gunakan **Opsi 2: GantonLauncher**); tidak perlu instal ulang penuh.
2. Jalankan **`CarlNX_Installer.exe`** (mendukung pergantian bahasa **EN / ID** langsung; otomatis mendeteksi `gta_sa.nro` jika diletakkan di sebelah folder atau di `switch/CarlNX/`).
3. Pilih folder **GTA: San Andreas PC v1.0** asli Anda dan folder tujuan di SD card Switch (`sdmc:/switch/CarlNX/`).
   - *Catatan:* Installer otomatis mem-patch salinan `models/txd/loadscs.txd` di SD card Anda dengan watermark intro CarlNX, peringatan anti-scam, dan QR Komunitas 1:1 (file PC asli Anda tidak pernah diubah).
4. *(Opsional)* Aktifkan **Efek Visual PS2** dan/atau pilih folder **MP3 User Tracks** Anda.
   - *(EKSPERIMENTAL)* Untuk mod, ekstrak **`CarlNX-Mods_v0.8.1.zip`** dari [**Rilis CarlNX-Mods**](https://github.com/Holymagi/CarlNX-Mods/releases) di sebelah folder installer, backup `switch/CarlNX/user/`, lalu centang **Install CarlNX-Mods**. Setelah itu buka **CarlNX (mods)**; ikon CarlNX biasa tetap menjalankan game tanpa mod.
5. Pastikan `sdmc:/switch/CarlNX/gta_sa.nro` sudah terpasang, lalu jalankan **CarlNX** melalui **Title Takeover**!

### Opsi 2: Update Langsung dari Switch Tanpa PC (`GantonLauncher`)
Setelah aset game PC v1.0 terpasang di microSD, Anda tidak perlu lagi mencolokkan Switch ke PC setiap kali ada pembaruan `gta_sa.nro`:
1. Unduh **`GantonLauncher.nro`** dari [**Rilis Holymagi/GantonLauncher**](https://github.com/Holymagi/GantonLauncher/releases).
2. Letakkan di `sdmc:/switch/GantonLauncher/GantonLauncher.nro` (bisa lewat PC, FTP HP/FTPD, atau card reader OTG).
3. Buka **GantonLauncher** lewat **Title Takeover (Full RAM)**, sambungkan ke Wi-Fi, lalu tekan **`X` (CEK UPDATE)** untuk mengunduh dan memasang update binary terverifikasi SHA-256 secara aman tanpa menyentuh aset game maupun save data.

<details>
<summary><b>Opsi 3: Struktur Folder Manual (Klik untuk membuka)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Binary homebrew CarlNX
├── gta_sa.elf.symbols.txt   # [Khusus mod] Harus dari rilis yang sama dengan gta_sa.nro
├── anim/                    # [Wajib] Dari PC v1.0
├── audio/                   # [Wajib] CONFIG, SFX, streams dari PC v1.0
├── data/                    # [Wajib] Dari PC v1.0
├── models/                  # [Wajib] Dari PC v1.0
├── movies/                  # [Opsional] Logo.mpg & GTAtitles.mpg dari PC v1.0 (pemutaran native pl_mpeg)
├── text/                    # [Wajib] Dari PC v1.0 (mod bahasa GXT ditaruh di sini)
├── carlnx_install.log       # Dibuat oleh CarlNX Installer
└── user/
    ├── Gallery/             # Foto kamera dalam game
    ├── User Tracks/         # Musik kustom .mp3 / .ogg / .wav
    ├── alsoft.ini           # Konfigurasi OpenAL Soft (dibuat otomatis)
    ├── settings.ini         # Pengaturan otomatis (Kontrol, Deadzone, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Log diagnostik non-blocking (yang lebih lama: carlnx.prev.log, carlnx.prev2-4.log)
    └── GTASAsf1..8.b        # Slot savegame (kompatibel PC v1.0)
```

</details>

### Kontrol Cepat
- **`L3 + R3`**: Buka / Tutup **Menu Debug, Cheat, Skin, Walkman (`AUDIO`) & Quick Spawner (`SPAWNER`)** 2 kolom
  - Di tab **`PLAYER`**: Pilih **`Enter PC Cheat Code (Keyboard)`** untuk mengetik kode cheat resmi PC v1.0 lewat keyboard native Switch (`swkbd`)
- **Layar Sentuh Handheld**: Ketuk menu Pause/Utama & slider; seret untuk menggeser peta, cubit 2 jari untuk zoom, tahan lama untuk pasang waypoint; ketuk tab/item & seret untuk menggulir di dalam Debug Menu
- **Options → Controller Setup**: Ganti tata letak **`MODERN`** / **`PS2 CLASSIC`** dan atur **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **Options → Controller Setup → Redefine Controls**: Atur ulang tombol Jalan Kaki dan Kendaraan secara terpisah
- **Options → Controller Setup → Joypad Settings**: Aktifkan **`GYRO AIMING`** dan atur **`GYRO SENSITIVITY`** / **`GYRO INVERT Y`**
- **`ZL` / `ZR`**: Bidik / Lock-On (dengan indikator darah NPC 3 segitiga) & Tembak *(Jalan Kaki, termasuk senjata berteropong)*; Rem/Mundur & Gas Analog *(Kendaraan)*
- **`L` / `R` / `A` (Kendaraan)**: Tengok Kiri (`L`), Tengok Kanan (`R`), Tengok Belakang (`L + R`), Rem Tangan (`A`)

---

## 🏗️ Arsitektur & Kompilasi dari Source

CarlNX menjaga kompatibilitas desktop upstream sekaligus mengisolasi kode Nintendo Switch (`#ifdef __SWITCH__`) pada lapisan platform yang bersih:
- **Inti Engine & Game (`src/Game/`)**: Dikompilasi ketat dengan `-std=gnu++98` (mengikuti `sa_modern`), termasuk `CarlNXDebugMenu`, `CarlNXWalkman`, dan `CarlNXTouch`.
- **Isolasi HorizonOS C11 (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`)**: Mengisolasi header `libnx`, kueri sidik jari sistem/hardware, crash dump `__libnx_exception_handler`, keyboard cheat `swkbd` (`PortSwitchShowCheatKeyboard()`), wrapper `SDL_OpenAudioDevice` `48000 Hz`, HD Rumble `HidVibrationDeviceHandle`, polling sentuh `hidGetTouchScreenStates()`, dan telemetri IPC/shared-memory SaltyNX di balik hook `extern "C"` guna mencegah konflik ABI C++98/C11.
- **Grafis, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR dengan reservasi *uniform queue* diperkuat & pertumbuhan dinamis), `cdstream` asinkron `pread` + mutex, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + User Tracks `dr_mp3`, serta `pl_mpeg` MIT (`port/linux/movie/`) untuk pemutaran video intro.
- **Perkakas BYOA Open-Source (`tools/installer/`)**: Installer Python `--onedir` yang dapat diaudit terbuka (`CustomTkinter` + `Pillow`, `build_public.ps1`, `version_info.txt`, `v0.8.1`, tautan Tako & Jetpack Downgrader) serta patcher splash RenderWare `.txd` (`carlnx_txd_patcher.py`).

### Cross-Compile `.nro` dengan devkitPro (`devkitA64`)
Pasang **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), lalu jalankan di terminal devkitPro MSYS2 / Linux:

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

File hasil build: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk panduan gaya kode, alur branch, dan Pull Request.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod penggantian file manual bisa jalan?**
  **Bisa.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, modifikasi data, dan paket bahasa `.gxt` kustom dapat bekerja bila diterapkan langsung pada file PC v1.0 Anda sebelum disalin ke Switch. *(Mod berat bersifat DWYOR dan umumnya berjalan di kisaran 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) didukung?**
  **Bisa, sebagai tambahan opsional yang masih EKSPERIMENTAL.** Plugin `.asi` x86 Windows standar tidak dapat berjalan di Switch, sehingga repositori terpisah [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) menyediakan port native ARM64 untuk **Ultimate ASI Loader** (`CarlNX-ASI.nro`), **CLEO5** (ter-sandbox khusus ke direktori CarlNX), dan **ModLoader** yang dikembangkan bersama **FuraHan**. Mulai `v0.8.1`, installer PC bisa memasangnya (lihat **Opsi 1**). Backup save Anda terlebih dahulu. Satu paket hanya cocok dengan `gta_sa.nro` dan `gta_sa.elf.symbols.txt` dari rilis yang menjadi pasangannya.

---

## 🛡️ Info Antivirus & Checksum SHA-256

> [!NOTE]
> **Info False-Positive `CarlNX_Installer`:** Mulai `v0.5.0`, installer Windows dikemas menggunakan **PyInstaller `--onedir --noupx`** dalam arsip `.zip` bersih dengan metadata PE `FileVersionInfo` lengkap dan modul native yang dirampingkan. Karena ini adalah build open-source tanpa sertifikat *code-signing* berbayar, beberapa mesin heuristik agresif di VirusTotal mungkin masih memberi tanda pada `CarlNX_Installer.exe` (build `v0.5.0` sebelumnya terdeteksi **Bersih / Undetected** di **SentinelOne Static ML** dan antivirus besar seperti `BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, dan `ClamAV`).
> Anda selalu bisa memeriksa atau menjalankan langsung kode sumber Python terbukanya: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) dan [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.8.1 BETA`) | Ukuran | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *(bundel)* | `25.74 MiB` | `ce15a707d2d90f6e595dcab6a5691375d77a1b1944b5d16466af12e34105016c` |
| `CarlNX_Installer_v0.8.1_win64.zip` *(di dalam bundel)* | `19.08 MiB` | `74e1375c80a8c3466abbc86ed23bdf10d8dc0f5db2fd3cdd94f41d96214fbb51` |
| `CarlNX_Installer.exe` *(di dalam ZIP installer)* | `3.36 MiB` | `29b50efffe9fbd76f978cabdad0f0579edbf771bd2abde4fa5072e37cbde891b` |
| `gta_sa.nro` *(di dalam bundel)* | `12.77 MiB` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *(di dalam bundel, untuk mod)* | `2.78 MiB` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

---

## 🐞 Masalah yang Diketahui
- Terkadang muncul jeda singkat saat teleport cepat atau berkendara kencang melintasi San Fierro akibat unggahan tekstur & buffer di Mesa/nouveau (profiling `rq thread:` memastikan kompilasi shader `0 ms/0` saat berkendara/teleport) — sudah berkurang berkat *upload buffer pool* `v0.8.0` serta pemakaian ulang tekstur dan budget streaming yang lebih besar di `v0.8.1`.
- Sedikit jeda buffer audio pertama off-thread dan lonjakan `draws=` langka saat cutscene / pasca-resume yang terus dipantau pada siklus stabilisasi `v0.8.x`.
- Meledakkan pesawat penumpang lewat Debug Menu saat cutscene penerbangan bisa membuat HUD dan tombol Start terkunci sampai aktivitas lain (misalnya lapangan tembak) meresetnya.
- `CarlNX-Mods` masih eksperimental: bisa membuat game crash atau merusak save, dan frame rate bisa lebih rendah dibanding tanpa mod.

---

## 🛠️ Peta Jalan (Roadmap)

### Aktif & Mendatang
- **`v0.8.0 BETA` (Kontrol, Gyro & Pembekuan Fitur Vanilla)**
  - [x] **Custom Button Remapping**: Pengaturan ulang tombol terpisah untuk Jalan Kaki & Kendaraan yang tersimpan di `settings.ini` lengkap dengan ikon prompt Switch dinamis
  - [x] **Gyro Aiming Opsional**: Bidikan sensor 6-sumbu C11 `libnx` (`HidSixAxisSensorState`, nonaktif secara bawaan) untuk bidikan bebas & senjata berteropong
  - [x] **Polesan Inti & GLES Upload Buffer Pool**: Teruji di hardware asli 58–60 FPS dalam sesi multi-jam Switch V1/V2, cache beat-header, serta artefak `gta_sa.elf.symbols.txt` untuk `CarlNX-Mods`
  - [x] **Sinkronisasi Rilis Final**: Sinkronisasi source/tag publik GPL-3.0 + lampiran `gta_sa.nro` mentah (untuk OTA `GantonLauncher`) & `.symbols.txt` di GitHub Releases
- **`v0.8.1 BETA` (Widescreen Fix, Stabilitas, Fitur Komunitas & Installer Mod)**
  - [x] **Audit Stabilitas Memori & Streaming**: Pool `CEntryExit` lebih besar (format save PC v1.0 tidak berubah), budget streaming hingga 128 MB, pemakaian ulang tekstur, dan GLES *upload buffer pool* yang lebih besar
  - [x] **Proper Widescreen Fix (HUD & Radar 16:9)**: Skala proporsional untuk HUD, radar, ikon senjata, dan teks pada layar 16:9 Switch
  - [x] **Mission Selector & Skin Karakter Cutscene/Cerita**: Lompat langsung ke misi cerita dan perluasan Safe Skin Changer dengan model khusus karakter cerita & cutscene
  - [x] **Integrasi Installer `CarlNX-Mods` Opsional & Update OTA**: Membuka dukungan opt-in ASI Loader + CLEO5 ter-sandbox + ModLoader pada Installer GUI PC (dengan validasi `.symbols.txt`) serta distribusi `.nro` mentah untuk update OTA via `GantonLauncher`
  - [x] **Diagnostik & Hotfix Komunitas**: Rotasi 5 file log, pengurangan peringatan file hilang palsu, perapian log save, dan perbaikan pasca-`v0.8.0`
- **`v0.8.2 BETA` (Penyempurnaan Frontend & Penutupan Bersih)**
  - [ ] **Penguatan Penutupan Thread Audio**: PR khusus teruji di hardware asli agar thread audio berhenti bersih saat keluar game
  - [ ] **Polesan Frontend & Stabilitas Inti**: Penyempurnaan bertahap menu, pengaturan, dan keandalan streaming yang aman C++98
- **`v0.9.0 RC` (Release Candidate 1 — Feature Freeze Pra-1.0)**
  - [ ] **Feature Freeze Pra-1.0**: Mengunci perilaku inti vanilla menjelang `v1.0.0`
  - [ ] **QA Menyeluruh Alur Cerita & Minigame**: Verifikasi penuh di Switch V1/V2/Lite (clock bawaan & OC), radio/Walkman, gyro, Widescreen Fix, dan 100% kompatibilitas save PC v1.0
  - [ ] **Stabilisasi ABI Ekosistem Mod**: Membekukan baseline simbol/header untuk `CarlNX-Mods` (`CarlNX-ASI.nro`, CLEO5, ModLoader)
- **`v0.9.1 RC` (Release Candidate 2 — Polesan Akhir Pra-Stabil)**
  - [ ] **Perbaikan Regresi & Kasus Tepi RC**: Menyelesaikan temuan akhir dari uji beban hardware `v0.9.0 RC`
  - [ ] **Verifikasi Final Installer & Rilis**: Validasi menyeluruh bundel vanilla + `CarlNX-Mods` opsional sebelum naik ke versi stabil
- **`v1.0.0 Stable` (Rilis Stabil Pertama & Ekosistem Mod Pendamping)**
  - [ ] **Baseline Stabil `gta_sa.nro` Vanilla**: Port Switch native siap pakai dengan kompatibilitas save PC v1.0 100%
  - [ ] **Rilis Resmi Pendamping `CarlNX-Mods`**: **CLEO5** ARM64 ter-sandbox, **ModLoader**, dan **Ultimate ASI Loader** (`CarlNX-ASI.nro`) bersama **FuraHan**
- **`v1.0.1` (Dukungan CJK / Multi-Bahasa)**
  - [ ] Dukungan UTF-8/GBK pada `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
- **`v1.2.0` (Gaya Menu PS2)**
  - [ ] Backport selektif aman-C++98 untuk **PlayStation 2 Menu Style** + tata letak Display Settings dengan fallback GXT aman
- **Riset Jangka Panjang**
  - [ ] Evaluasi migrasi backend grafis **`deko3d`**, dukungan codec **Opus** pada User Tracks, serta pengembangan lanjutan perkakas `CarlNX-Mods`

<details>
<summary><b>Rilis Selesai (v0.2.0 – v0.7.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Perbaikan crash New Game, boot Switch asli, save atomik 8 slot `sdmc:/`, audio OpenAL Soft + Vorbis, User Tracks `dr_mp3`, kunci Joypad + ikon Switch Kenney, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: HD Rumble `libnx` native, baseline `cdstream` (`pread` + mutex) stabil, perbaikan *double-free* `CAETrackLoader`, keluar bersih ke `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Installer GUI Windows dwibahasa (**EN / ID**), **Efek Visual PS2** aset murni opsional, **Menu Debug & Cheat** 2 kolom (`L3 + R3`), indikator darah lock-on NPC 3 segitiga, dukungan lokalisasi GXT teruji, stabilitas uji beban 8+ jam
- [x] **`v0.4.1 BETA`**: Perbaikan kebocoran input Debug Menu, pemisahan kontrol kendaraan `R`/`A` dengan migrasi otomatis, perbaikan prompt Barbershop/Mod Shop/Wager, tembakan senjata berteropong (`ZL` + `ZR`) & perbaikan audio *quick-fire*, versi terpadu `0.4.1` & rotasi `carlnx.prev.log`, splash intro RenderWare native & QR Komunitas 1:1 tajam lewat patcher TXD BYOA, serta installer `--noupx`
- [x] **`v0.5.0 BETA`**: Perbaikan jeda ~2,8 detik interior hening & log nama radio, konfigurasi OpenAL `alsoft.ini`, seek table `dr_mp3`, deadzone radial 2D & tata letak `MODERN`/`PS2 CLASSIC`, analog `ZL`/`ZR` terkalibrasi, dukungan overlay native C11 **SaltyNX / Status Monitor**, serta installer `--onedir` `.zip` dengan metadata PE
- [x] **`v0.6.0 BETA`**: Perombakan Menu Debug/Cheat 2 kolom + Ped Spawner & Safe Skin Changer (`RESTORE CJ`), Walkman Mode (radio jalan kaki) + penguatan skip User Tracks & `GetBeatInfo`, navigasi Layar Sentuh Handheld native + kursor PC tersembunyi, perbaikan *heap overrun* render-queue `ES2Shader::Select()`, panduan Forwarder NRO-ke-NSP lokal kunci sendiri & pembersihan binary lama
- [x] **`v0.7.0 BETA`**: Logging diagnostik non-blocking core-2 + sidik jari HW/emulator + offset crash `__libnx_exception_handler`, video intro `pl_mpeg` MIT (0 frame drop), cache beat-header Lowrider 30.0 FPS + wrapper OpenAL `48000 Hz` + radio non-blocking + readback Camera Gallery 142–153 ms + filter sleep, input cheat PC `swkbd` native + 17 cheat kendaraan + tab `SPAWNER` (`46` ID terverifikasi), dan installer publik `v0.7.0` (**Tako**, **Jetpack Downgrader**, splash anti-scam)

</details>

---

## 🐛 Pelaporan Bug
Saat membuka *issue* untuk crash, *freeze*, atau bug audio, mohon sertakan:
1. Versi firmware Switch / Atmosphere, detail kartu microSD, dan profil clock (bawaan vs. OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` (dan `carlnx.prev.log` + laporan crash Atmosphère jika crash) dari `sdmc:/switch/CarlNX/user/`, serta `carlnx_install.log` dari `sdmc:/switch/CarlNX/`.

---

## 🤝 Komunitas, Dukungan & Kredit

Kami terbuka untuk **Beta Tester hardware asli** dan **Pengembang C++ / Homebrew Switch**! Mohon baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Hub OTA Pendamping (`GantonLauncher`)**: [https://github.com/Holymagi/GantonLauncher](https://github.com/Holymagi/GantonLauncher)
- **Discord** *(Ganton Project / NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Grup WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Channel WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Donasi Opsional (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — mendukung pembayaran **Indonesia & Internasional** (Kartu, QRIS, e-wallet) *(100% sukarela — CarlNX akan selalu gratis dan open-source)*

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi C++ *matching* upstream untuk GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Toolchain homebrew Nintendo Switch
- **OpenAL Soft** — Backend pemutaran audio
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Dekoder single-header MIT MPEG-1/MP2 untuk video intro boot
- **[MasaGratoR](https://github.com/masagrator)** — Protokol SaltyNX & Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon tombol Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 single-header untuk User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Downgrader PC v1.0 berbasis *patch* open-source yang direkomendasikan di dalam installer (tautan eksternal, tidak dibundel)
- **Aset Opsional Efek Visual PS2** (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — mengembalikan tampilan versi PS2. `SEABED.IPL` berasal dari *PS2 Timecyc & Seabed* oleh **Kevin**. Tahu siapa yang membagikan file lainnya? Silakan buka issue agar kami bisa mencantumkan kreditnya
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Pengembang utama, port Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Co-developer & pengujian beta (GInput, referensi log diagnostik via `Fura3DXPlus`, port ARM64 **`CarlNX-Mods`** ASI Loader / CLEO5 / ModLoader)
- **Beta Tester & Komunitas** — **Poro**, **Makiii**, **wwwwwe4331**, **Young Fellas**, **Rain (`rainftp`)**, **multifucctional**, **TwinFauza**, **StevensND** (referensi overlay homebrew SaltyNX), **Maulana Alif Ramadhan** (mod GXT Bahasa Indonesia yang diuji di CarlNX), serta komunitas Ganton Project / NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur, analisis akar masalah & bantuan kode)
- **Gemini** — Kontributor AI (debugging, analisis log telemetri, perencanaan rilis & dokumentasi)

---

## 📄 Lisensi

- **CarlNX (Project Ganton)** lapisan platform Nintendo Switch (`port/linux/`), skrip build, perkakas installer BYOA (`tools/installer/`), dan dokumentasi:
  **Hak Cipta © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** beserta para kontributornya.

Seluruh kode sumber asli dan perkakas dalam repositori ini adalah perangkat lunak bebas berlisensi **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — lihat file [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup dan tidak memberikan hak apa pun atas:
- **Grand Theft Auto: San Andreas**: Seluruh file eksekutabel, data, audio, dan aset game asli merupakan milik Rockstar Games dan Take-Two Interactive. Tidak ada file game berhak cipta maupun ROM yang disertakan di repositori ini — **sepenuhnya BYOA**.
- **Pustaka, alat & aset pihak ketiga**: Pustaka di `thirdparty/` dan `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, dsb.), `devkitPro`/`libnx`, `OpenAL Soft`, ikon input Switch **Kenney** (`CC0`), serta alat eksternal tertaut (seperti **Jetpack Downgrader**) tetap tunduk pada lisensinya masing-masing.
