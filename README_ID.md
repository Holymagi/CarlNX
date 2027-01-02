<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b> • <a href="README_ZH.md">🇨🇳 中文</a> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>Port native ARM64 Nintendo Switch (<code>libnx</code>) untuk Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Gratis, open source, dan sepenuhnya BYOA: file game Anda siapkan sendiri.<br>
  Berbasis dekompilasi <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2">
    <img src="https://img.shields.io/badge/Rilis-v1.0.2%20Stable-brightgreen?style=for-the-badge&logo=github" alt="v1.0.2 Stable">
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
    <img src="https://img.shields.io/badge/Support-Tako%20(Worldwide%20%2F%20PayPal)-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Support on Tako (Worldwide & Indonesia)">
  </a>
  <a href="https://ko-fi.com/gantonproject">
    <img src="https://img.shields.io/badge/Support-Ko--fi-FF6433?style=for-the-badge&logo=kofi&logoColor=white" alt="Support on Ko-fi">
  </a>
</p>

<p>
  <a href="#persyaratan">Persyaratan</a> •
  <a href="#instalasi">Instalasi</a> •
  <a href="#fitur">Fitur</a> •
  <a href="#kontrol">Kontrol</a> •
  <a href="#settingsini">settings.ini</a> •
  <a href="#mengatasi-masalah--faq">Mengatasi Masalah</a> •
  <a href="#melaporkan-bug">Lapor Bug</a> •
  <a href="#kompilasi-dari-source">Kompilasi</a> •
  <a href="#komunitas--kredit">Kredit</a>
</p>

</div>

---

CarlNX menjalankan San Andreas versi PC langsung di Switch sebagai aplikasi homebrew (`gta_sa.nro`). Ini bukan emulator, bukan streaming, dan bukan port versi Mobile / Definitive Edition. Kode gamenya dikompilasi untuk prosesor ARM64 Switch dan memakai `libnx`, OpenGL ES (Mesa), serta OpenAL Soft.

> [!WARNING]
> **File game tidak disertakan.** CarlNX tidak berisi data Rockstar Games / Take-Two Interactive, file executable, paket `.nsp`, maupun key. Anda perlu salinan GTA: San Andreas PC milik sendiri yang diperoleh secara legal.
>
> CarlNX gratis. Kalau Anda membayar untuk mendapatkannya, Anda kena tipu. "NX" hanyalah nama kode Switch dari Nintendo; proyek ini tidak berafiliasi dengan grup lain mana pun.

---

## Persyaratan

### Konsol
- Nintendo Switch dengan **Atmosphère**.
- Kartu microSD berformat **FAT32**, sebaiknya kelas A2, dengan ruang kosong sekitar 5 GB. Hindari **exFAT**: di konsol homebrew, file di exFAT jauh lebih rawan korup setelah crash atau mati mendadak.
- Jalankan lewat **Title Takeover**, bukan dari Album. Lihat [Menjalankan game](#menjalankan-game).

### File game
> [!IMPORTANT]
> **Pakai file asli PC versi 1.0 yang bersih dan belum dimodifikasi.**

| Salinan Anda | Bisa dipakai? |
| :--- | :--- |
| PC **v1.0** asli, bersih, tanpa mod | ✅ Ya |
| Disc PC v1.01 / v2.0, Steam, atau Rockstar Games Launcher milik sendiri | ✅ Setelah di-downgrade ke v1.0. Lihat [panduan dump](readme-dump_ID.md) |
| Versi "ripped", "repack", atau "lite", atau paket yang sudah berisi mod | ❌ Tidak. Audio dan file lain sering hilang, diperkecil, atau diubah |
| Versi Android, iOS, PS2, atau Xbox | ❌ Tidak |
| The Trilogy – The Definitive Edition | ❌ Tidak |

Folder `audio` yang lengkap berukuran minimal 2,4 GB dan punya 16 file di `audio/streams`.

**Baru pertama kali?** Panduan dump langkah demi langkah mencakup DVD, Steam, dan Rockstar Games Launcher: [🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

---

## Instalasi

### Instalasi pertama dengan installer PC (Windows)
Installer memeriksa salinan PC Anda, termasuk file suaranya, lalu menyalinnya ke SD card bersama `gta_sa.nro`.

1. Unduh `CarlNX_v1.0.0.zip` dari [rilis v1.0.0](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.0). Ekstrak, lalu ekstrak `CarlNX_Installer_v1.0.0_win64.zip` di dalamnya. Biarkan folder `_internal` tetap di sebelah `CarlNX_Installer.exe`.
2. Jalankan `CarlNX_Installer.exe`. Pilih folder PC v1.0 Anda yang bersih dan folder tujuan `sdmc:/switch/CarlNX/`. File di PC tidak pernah diubah; salinan di SD card diberi pemberitahuan CarlNX pada layar loading-nya (`models/txd/loadscs.txd`).
3. Unduh `gta_sa.nro` dari [rilis v1.0.2](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2), lalu timpa `sdmc:/switch/CarlNX/gta_sa.nro`. Installer-nya masih versi `v1.0.0`, begitu juga `gta_sa.nro` yang disalinnya.

**Linux (x86-64):** [`tools/installer/build_linux.sh`](tools/installer/build_linux.sh) membuat installer yang sama sebagai `.AppImage` dan `.tar.gz` (butuh `podman` atau `docker`).

### Instalasi pertama secara manual
Salin folder dari game PC v1.0 Anda yang bersih sampai isi SD card seperti ini:

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX, dari halaman rilis
├── anim/                    # Wajib
├── audio/                   # Wajib: CONFIG, SFX, dan streams
├── data/                    # Wajib
├── models/                  # Wajib
├── text/                    # Wajib
├── movies/                  # Opsional: Logo.mpg dan GTAtitles.mpg
├── carlnx_benchmark.txt     # Dibuat oleh benchmark
└── user/                    # Dibuat saat pertama kali dijalankan
    ├── GTASAsf1..8.b        # Save game, kompatibel dengan PC v1.0
    ├── settings.ini         # Pengaturan CarlNX
    ├── carlnx.log           # Log diagnostik, plus carlnx.prev.log sampai prev4.log
    ├── carlnx_shaders.txt   # Shader yang disiapkan saat start berikutnya
    ├── alsoft.ini           # Pengaturan OpenAL Soft
    ├── Gallery/             # Foto dari kamera dalam game
    └── User Tracks/         # Musik .mp3, .ogg, dan .wav Anda
```

### Update
Cadangkan `sdmc:/switch/CarlNX/user/`, lalu timpa `gta_sa.nro`. File game, pengaturan, dan save Anda tidak berubah.

Anda juga bisa update lewat Wi-Fi tanpa PC dengan [**GantonLauncher**](https://github.com/Holymagi/GantonLauncher), yang memeriksa SHA-256 setiap unduhan.

### Menjalankan game
1. Tahan **`R`** saat membuka game apa pun yang terpasang, dan jangan dilepas sampai Homebrew Menu terbuka. Ini yang disebut **Title Takeover**, dan CarlNX jadi mendapat seluruh memori konsol (sekitar 3,2 GB).
2. Pilih **CarlNX**.

> [!IMPORTANT]
> **Jangan menjalankan CarlNX dari Album (Applet Mode).** Di sana hanya tersedia memori sekitar 400 MB, jadi tidak didukung. Baris `UNIT MODE CHECK` di layar boot harus bertuliskan `TITLE TAKEOVER`.

Kalau ingin ikon di HOME Menu, buat forwarder sendiri dengan [panduan ini](docs/nro-to-nsp-forwarder.md). Rilis resmi hanya berisi `.nro`.

---

## Yang Baru di v1.0.2

- **Crash diperbaiki:** membuka bengkel modifikasi sambil jalan kaki lewat Debug Menu (`CARMOD1`, `CARMOD2`, `CARMOD3`) tidak lagi menutup game.
- **Bar FPS, `DETAILS`:** baris baru berisi waktu GPU per frame, puncaknya, dan tingkat MSAA yang benar-benar dipakai driver grafis. Selama `DETAILS` aktif, semuanya juga dicatat di `carlnx.log`, jadi laporan performa lebih jelas.
- **Efek roda:** asap ban, pasir, debu, dan cipratan air di Switch kini digambar dengan partikel yang lebih sedikit tetapi lebih pekat, supaya beban gambar GPU berkurang.

---

## Fitur

### Game
- Game PC v1.0 dengan **8 slot save**, kompatibel dengan save PC v1.0.
- Video intro asli, kalau Anda menyalin folder `movies`.
- HUD, radar, menu, dan peta **layar lebar 16:9** yang proporsional.

### CarlNX Signature Sky
- Warna langit khas CarlNX untuk tiap kota, jam, dan cuaca. Pilih `CARLNX` atau `VANILLA PC` di `Options → Display → SKY THEME` (`SkyTheme` di [settings.ini](#settingsini)). File `timecyc.dat` Anda tidak pernah diubah.

![Warna langit jam 02:00 sampai 22:30 dalam 13 jenis cuaca, berdampingan: Vanilla PC, PS2 Ori, dan CarlNX](https://imglink.cc/cdn/JPosqrq2Gd.png)

*Warna langit hasil hitungan. Kiri: Vanilla PC. Tengah: PS2 Ori. Kanan: CarlNX, dengan 0% clipping warna (Vanilla PC 38,5%, PS2 10,0%).*

### Handheld dan Docked
- Berjalan di kedua mode, dan aman saat dipasang atau dilepas dari dock di tengah permainan.
- Game dimulai di 1280×720. Anda bisa memilih 1920×1080 di pengaturan Display.
- **Layar sentuh** di mode handheld untuk menu, peta (geser, cubit untuk zoom, tahan untuk waypoint), dan Debug Menu.
- `VSYNC` bisa dinyalakan atau dimatikan, dan pembatas FPS: 25, 30, 60, 90, 120, 140, 300, atau tanpa batas.

### Kontroler
- Layar **Controller Setup** dengan gambar Joy-Con dan Pro Controller, serta deteksi otomatis.
- Dua susunan tombol, **MODERN** dan **PS2 CLASSIC**, dengan pengaturan ulang tombol terpisah untuk jalan kaki dan kendaraan.
- **HD Rumble** dengan arah kiri / kanan dan rasa getar berbeda untuk senjata, tabrakan, ledakan, dan kendaraan. Kekuatan: 50%, 75%, atau 100%.
- **Bidik gyro** untuk free aim dan senjata ber-scope (default mati).

### Audio
- **OpenAL Soft** 48 kHz: efek suara, dialog, dan semua stasiun radio.
- **User Tracks**: taruh file `.mp3`, `.ogg`, atau `.wav` di `user/User Tracks/`.
- **Walkman Mode**: dengarkan radio sambil jalan kaki.

### Debug Menu (`L3 + R3`)
- Cheat, senjata, kendaraan, cuaca, waktu, kecepatan game, dan keyboard untuk kode cheat PC.
- 101 misi cerita, interior, 35 teleport, dan 31 skin karakter cerita.
- **Freecam** untuk foto dan video: mode tripod, 24 pose CJ, zoom, kemiringan kamera, slow motion, dan layar bersih.
- **Benchmark**: 5 lokasi tetap dengan FPS rata-rata, 1% low, waktu per frame untuk game, render thread, dan GPU, patah-patah beserta penyebabnya, dan apa yang membatasi FPS. Laporannya disimpan ke `carlnx_benchmark.txt`.
- **Upscaler / Sharpening** (eksperimental, default mati): AMD CAS, SGSR v1, dan FSR 1.0. HUD dan menu tetap di resolusi penuh.

### Layar Boot dan Shutdown
- **Boot check** bergaya mesin arcade menampilkan konsol, firmware, file game, dan output suara. Lanjut sendiri setelah 10 detik, atau tekan `A` / `+`. `L3 + R3` membuka tes suara.
- Kalau ada file penting yang hilang, layar peringatan menyebutkan namanya disertai bunyi beep.
- **Shutdown check** menampilkan apa saja yang disimpan dan dihentikan selama sekitar 2 detik. Yang gagal ditandai merah.

### Diagnostik
- **`user/carlnx.log`** mencatat konsol, pengaturan, memori, performa, patah-patah, dan error. Log empat sesi sebelumnya juga disimpan.
- Saat crash, log berisi alamat yang bisa dilacak developer dengan `gta_sa.elf.symbols.txt`.
- Clock hanya dibaca. CarlNX tidak pernah mengubah pengaturan `sys-clk` Anda.
- FPS dan resolusi live di Status Monitor (opsional), lewat **SaltyNX** 0.7.0 atau lebih baru.

### Performa
Hasil benchmark bawaan `v1.0.0-rc2` di dua Switch V2, pada 1280×720 dengan VSYNC dan pembatas FPS mati:

| FPS rata-rata | Handheld, 1020 / 307 / 1331 MHz, SGSR v1 | Docked, 1020 / 768 / 1600 MHz, AMD CAS |
| :--- | ---: | ---: |
| Grove Street | 57,9 | 55,9 |
| Vinewood | 42,9 | 41,4 |
| Downtown Los Santos | 47,3 | 52,7 |
| Gant Bridge | 86,6 | 80,2 |
| Las Venturas Strip | 37,8 | 32,7 |

Urutan clock adalah CPU / GPU / RAM. Di kebanyakan tempat, CPU yang jadi batasnya, jadi menurunkan resolusi atau memakai upscaler tidak banyak membantu. Supaya FPS stabil, atur pembatasnya ke 30.

---

## Kontrol

| Tombol | Fungsi |
| :--- | :--- |
| `L3 + R3` | Buka atau tutup Debug Menu |
| `ZL` / `ZR` saat jalan kaki | Bidik / tembak |
| `ZL` / `ZR` di kendaraan | Rem dan mundur / gas |
| `L` / `R` / `L + R` di kendaraan | Lihat kiri / kanan / belakang |
| `A` di kendaraan | Rem tangan |

Ini susunan bawaan MODERN. Ubah di `Options → Controller Setup → Redefine Controls`.

<details>
<summary><b>Kontrol Freecam</b></summary>

Mulai dari `Debug Menu → FREECAM`.

| Tombol | Fungsi |
| :--- | :--- |
| `MINUS` | Berpindah antara menggerakkan kamera dan mengendalikan CJ (tripod) |
| `R3` | Di mode tripod, kamera terus mengikuti CJ |
| `X` | Waktu: 1.0x, 0.5x, 0.25x, berhenti |
| `Y` | Sembunyikan atau tampilkan overlay |
| `D-pad ←/→` | Pose CJ sebelumnya / berikutnya |
| `D-pad ↑/↓` | Zoom |
| `L + D-pad ←/→` | Putar CJ |
| `L + D-pad ↑/↓` | Geser gerakan pose sedikit demi sedikit |
| `R + D-pad ←/→` | Miringkan kamera |
| `R + D-pad ↑/↓` | Jeda atau ulang pose / kembalikan zoom dan kemiringan |

</details>

---

## settings.ini

`sdmc:/switch/CarlNX/user/settings.ini` dibuat saat game pertama kali dijalankan. Sebagian besar isinya juga ada di menu game. Edit file ini hanya saat game ditutup.

| Pengaturan | Default | Nilai |
| :--- | :---: | :--- |
| `SaltyNXOverlay` | `0` | `1` mengirim FPS dan resolusi ke Status Monitor. Butuh SaltyNX 0.7.0 atau lebih baru. File dari `v0.8.0` atau lebih lama mungkin masih berisi `1` |
| `Renderer` | `gles2` | OpenGL ES, satu-satunya renderer di build Switch. Biarkan apa adanya |
| `StreamingBudgetMB` | `0` | Memori untuk memuat dunia game. `0` otomatis (sampai 128 MB); `50`–`256` untuk mengatur sendiri |
| `VSync` | `1` | `0` mematikannya |
| `SkyTheme` | `1` | Warna langit: `1` khas CarlNX, `0` bawaan PC. Bisa juga lewat `Options → Display → SKY THEME`. Kalau `timecyc.dat` Anda dari mod, warna mod itu yang selalu dipakai |
| `FrameLimit` | – | Ditulis oleh `Options → Display → Advanced → Frame Limiter`, yang awalnya 30. Ubah di sana, bukan di sini |
| `FXAA` | `0` | `1` menyalakan penghalus tepi |
| `Vibration` | `1` | `0` mematikan HD Rumble |
| `VibrationStrength` | `75` | `50`, `75`, atau `100` |
| `ControllerLayout` | `0` | `0` MODERN, `1` PS2 CLASSIC |
| `StickDeadzone` | `14` | `6`–`30` (%) |
| `CameraSensitivity`, `AimSensitivity` | `100` | `50`–`200` (%) |
| `GyroAim` | `0` | `1` menyalakan bidik gyro |
| `GyroSensitivity` | `100` | `50`–`300` (%) |
| `GyroInvertY` | `0` | `1` membalik atas dan bawah |
| `ShowFPS` | `1` | Bar FPS: `1` satu baris, `2` menambah rincian waktu frame, waktu GPU, tingkat MSAA, clock, suhu, dan memori. `0` menyembunyikannya dan mematikan catatan performa di `carlnx.log`. Biarkan menyala saat melaporkan masalah |
| `DbgUpscaler` | `0` | `0` mematikan upscaler eksperimental, misalnya kalau menimbulkan masalah |

---

## Mengatasi Masalah / FAQ

### Game crash di menu utama, dan log berisi `pread failed on AUDIO\SFX\GENRL`
CarlNX menemukan file suaranya, tetapi tidak bisa membacanya. Penyebab yang umum:
- folder `audio` rusak, karena penyalinan terputus atau SD card bermasalah
- file berasal dari versi ripped, repack, bermod, atau versi game yang berbeda
- `audio/CONFIG` dan `audio/SFX` berasal dari dua salinan yang berbeda

**Cocokkan ukuran ini** (di Windows: klik kanan file → Properties → *Size*, bukan *Size on disk*):

| File PC v1.0 bersih | Ukuran persis |
| :--- | ---: |
| `audio/SFX/GENRL` | 25.170.572 bytes (24,0 MB) |
| `audio/CONFIG/BankLkup.dat` | 8.520 bytes (8,32 KB) |
| `audio/CONFIG/BankSlot.dat` | 216.902 bytes (211 KB) |
| `audio/CONFIG/PakFiles.dat` | 468 bytes |

**Cara memperbaiki:**
1. Hapus seluruh folder `sdmc:/switch/CarlNX/audio/`. Save Anda ada di `user/`, jadi tidak ikut terhapus.
2. Salin ulang folder `audio` secara lengkap dari PC v1.0 yang bersih. Jangan mencampur file dari salinan berbeda.
3. Lepaskan kartu dengan aman (Eject), lalu cek ukuran file di kartunya.
4. Kalau ukurannya sudah benar tetapi error tetap muncul, kemungkinan besar kartunya yang bermasalah. Cadangkan isinya, periksa kartunya, lalu format ke **FAT32** atau coba kartu lain.

### Kartu microSD apa yang sebaiknya dipakai?
Pakai kartu asli dari merek yang jelas:
- **Format:** **FAT32**, bukan exFAT.
- **Kelas:** **A1** atau **A2**. Utamakan **A2** untuk performa terbaik saat bermain, karena game membaca banyak file kecil selama Anda berpindah tempat.
- **Rating kecepatan:** **U3 / V30**.

Hindari kartu generik atau palsu, serta kartu tanpa tanda A1 atau A2 (kadang disebut "A0"). Kartu seperti itu bisa gagal saat game sedang membaca data. Akibatnya bisa berupa I/O error pada file audio seperti `AUDIO\SFX\GENRL`, patah-patah, atau crash.

### Game langsung tertutup saat dibuka, atau kehabisan memori
Kemungkinan Anda membukanya dari Album. Pakai [Title Takeover](#menjalankan-game).

### Layar boot menampilkan `CAUTION : BOOT ERROR`
Ada file game yang hilang, dan namanya disebutkan di layar. Salin dari folder PC v1.0 Anda yang bersih ke `sdmc:/switch/CarlNX/`.

### Tidak ada suara, atau radio bisu
Pastikan `audio/streams` punya 16 file dan folder `audio` berukuran minimal 2,4 GB. Versi ripped sering tidak punya radio dan dialog.

### Apakah bisa pakai mod?
Pastikan game berjalan dulu dengan file bersih. Setelah itu:
- **Mod ganti file** (`gta3.img`, tekstur, data, teks `.gxt`) bisa saja berjalan, dengan risiko sendiri. Mohon jangan melaporkan bug dari salinan bermod.
- Plugin **CLEO, ModLoader, dan ASI** untuk Windows tidak bisa berjalan di Switch. Proyek terpisah [CarlNX-Mods](https://github.com/Holymagi/CarlNX-Mods), yang masih eksperimental, punya versi ARM64-nya dan dibuat bersama FuraHan. Paket mod hanya cocok dengan rilis CarlNX yang persis menjadi dasarnya.

### Masalah yang diketahui
- Saat pertama kali mengunjungi suatu area, game bisa patah-patah sebentar karena shader dan tekstur baru sedang disiapkan.
- Di mode tripod Freecam, sniper, RPG, dan kamera tidak bisa dipakai, dan detail jauh berkurang kalau CJ berjalan jauh.
- Meledakkan pesawat penumpang dari Debug Menu saat cutscene penerbangan bisa mengunci HUD dan tombol `+` sampai aktivitas lain memulihkannya.
- SGSR v1 dan FSR 1.0 belum diuji di mode docked.

---

## Melaporkan Bug

Cari dulu di [daftar issue](https://github.com/Holymagi/CarlNX/issues). Kalau belum ada, buka issue baru dengan:

1. **`sdmc:/switch/CarlNX/user/carlnx.log`, dilampirkan sebagai file. Ini wajib.** Log baru dibuat setiap kali game dijalankan, jadi salin dulu sebelum membuka game lagi. Kalau sudah telanjur, lampirkan `carlnx.prev.log`.
2. Versi CarlNX, model Switch, firmware, dan versi Atmosphère, sedang handheld atau docked, dan overclock kalau ada.
3. Apa yang Anda lakukan, apa yang seharusnya terjadi, dan apa yang terjadi. Foto atau video pendek akan membantu.
4. Untuk masalah performa, sertakan `carlnx_benchmark.txt`. Untuk crash, sertakan juga laporan di `sdmc:/atmosphere/crash_reports/`.

> [!CAUTION]
> **Jangan pernah menyebut, menautkan, atau membagikan situs unduhan game, repack, atau file game** di issue, komentar, maupun pull request. Kiriman seperti itu akan dihapus. Dukungan hanya untuk salinan PC v1.0 yang bersih.

---

## Kompilasi dari Source

Pasang devkitPro dengan `switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, dan `switch-zlib`. Lalu, di shell devkitPro:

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

Hasilnya ada di `build/switch/gta_sa.nro`.

| Folder | Isi |
| :--- | :--- |
| `src/Game/` | Kode game dalam C++98, dengan perubahan untuk Switch di balik `#ifdef __SWITCH__` |
| `port/linux/platform/` | Lapisan platform. Panggilan `libnx` ditaruh di file C11 seperti `switch_boot.c` dan `switch_diag.c` |
| `port/linux/renderer/` | Renderer OpenGL ES |
| `tools/installer/` | Installer PC, dalam Python |

Baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka pull request.

---

## Checksum

Ukuran dan SHA-256 `gta_sa.nro` dan `gta_sa.elf.symbols.txt` ada di [halaman rilis v1.0.2](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2). File symbols hanya dibutuhkan untuk laporan crash dan mod.

| File | Ukuran | SHA-256 |
| :--- | ---: | :--- |
| `gta_sa.nro` (v1.0.2) | 13.642.865 bytes | `a688888163c9f420302d77a0652b13ad3634b4d6b7a7d4f14f0faf58b3de1b8f` |
| `gta_sa.elf.symbols.txt` (v1.0.2) | 2.947.423 bytes | `cb4fd854cab92e7e49693ecacb33d4d832b4c8300cf5c4c65409d3e1f0df8b7b` |

<details>
<summary><b>Checksum installer PC (v1.0.0) dan catatan antivirus</b></summary>

Installer Windows bersifat open source, dibuat dengan PyInstaller, dan tidak punya tanda tangan digital, jadi sebagian antivirus bisa salah mendeteksinya. Anda bisa membaca atau menjalankan kodenya sendiri: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py).

| File | Ukuran | SHA-256 |
| :--- | ---: | :--- |
| `CarlNX_v1.0.0.zip` | 22.20 MiB | `b55092d678a6180a63f831ca4bd3c1672d0dbb5182d631ed68cd2845a16fae44` |
| `CarlNX_Installer_v1.0.0_win64.zip` | 15.54 MiB | `953a5047e6689ee1b0221711564a207830f2db1d31c51144261fe92d84cef085` |
| `CarlNX_Installer.exe` | 3.37 MiB | `d128a752bf5962b013615e90359b7f971b342d9011cdeb5db43721165f3cd235` |

</details>

---

## Roadmap

- **`v1.0.3`**: dukungan teks Mandarin, Jepang, dan Korea
- **`v1.2.0`**: gaya menu PlayStation 2 (opsional)
- **Riset**: renderer `deko3d`, User Tracks Opus, dan alat CarlNX-Mods lainnya

Perubahan di versi sebelumnya ada di [halaman rilis](https://github.com/Holymagi/CarlNX/releases).

---

## Komunitas & Kredit

- **Discord** (Ganton Project / NS3DX+ / CarlNX): [discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp**: [grup](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H) • [saluran](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Donasi** (opsional): [Tako](https://tako.id/hananookleafproject/gift) — bisa digunakan dari dalam maupun luar Indonesia (mendukung pembayaran internasional lewat PayPal dan Visa/Mastercard via PayPal, serta e-wallet lokal/regional & QRIS). CarlNX akan selalu gratis.
- **Ko-fi** (donasi, opsional): [ko-fi.com/gantonproject](https://ko-fi.com/gantonproject)

### Tim
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — pengembang utama, port Switch dan pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — co-developer dan penguji (GInput, referensi logging diagnostik lewat `Fura3DXPlus`, CarlNX-Mods)
- **Penguji dan komunitas** — Poro, Makiii, wwwwwe4331, Young Fellas, Rain (`rainftp`), multifucctional, TwinFauza, StevensND (referensi overlay homebrew SaltyNX), Maulana Alif Ramadhan (mod GXT Bahasa Indonesia yang diuji di CarlNX), dan seluruh komunitas Ganton Project / NS3DX+ / CarlNX
- **Claude** dan **Gemini** — kontributor AI (kode, debugging, analisis log, dan dokumentasi)

### Dibangun dengan
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — dekompilasi GTA: San Andreas PC v1.0
- **devkitPro / libnx** — toolchain homebrew Switch
- **OpenAL Soft** — audio
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg)** (Dominic Szablewski) — video intro
- **dr_mp3** (mackron) — User Tracks MP3
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS dan FSR 1.0** (MIT), **[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr)** (Qualcomm, BSD-3-Clause) — shader upscaler ([lisensi](docs/third-party.md))
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX dan Status Monitor
- **[Kenney](https://kenney.nl/assets/input-prompts)** — ikon tombol Switch (CC0)
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — downgrader ke PC v1.0 (hanya ditautkan, tidak disertakan)

---

## Lisensi

Lapisan platform CarlNX (`port/linux/`), skrip build, installer, dan dokumentasi: **Hak Cipta © 2026 Kishishako Magi / Holymagi (Project Ganton)**. Engine-nya dibangun di atas [Almamu/sa_modern](https://github.com/Almamu/sa_modern) dan karya para kontributornya.

Semua kode sumber asli dan alat di sini adalah perangkat lunak bebas berlisensi **GNU General Public License v3.0 atau lebih baru** (`GPL-3.0-or-later`). Lihat [LICENSE](LICENSE).

Lisensi ini **tidak** mencakup:
- **Grand Theft Auto: San Andreas.** Game, file executable, data, dan audionya milik Rockstar Games dan Take-Two Interactive. Tidak satu pun ada di repositori ini.
- **Library, alat, dan aset pihak ketiga**, yang tetap mengikuti lisensinya masing-masing.
