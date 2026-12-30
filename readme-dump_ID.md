<div align="center">

<h1>Cara Dump & Menyiapkan GTA: San Andreas PC v1.0 untuk CarlNX</h1>

<p>
  <a href="readme-dump.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b> • <a href="readme-dump_ZH.md">🇨🇳 中文</a> • <a href="readme-dump_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>Panduan Ramah Pemula untuk Versi DVD / CD Ritel, Steam, dan Rockstar Games Launcher (RGL)</b><br>
  Murni BYOA (<i>Bring Your Own Assets</i>) — langkah demi langkah dari game PC original kamu sampai siap jalan di Nintendo Switch.
</p>

<p>
  <a href="README_ID.md">
    <img src="https://img.shields.io/badge/%E2%86%90%20Kembali%20ke-README%20Utama-blue?style=for-the-badge&logo=github" alt="Kembali ke README Utama">
  </a>
  <a href="https://github.com/Zalexanninev15/Jetpack-Downgrader/releases">
    <img src="https://img.shields.io/badge/Alat-Jetpack%20Downgrader-2EA44F?style=for-the-badge&logo=github" alt="Jetpack Downgrader">
  </a>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">
    <img src="https://img.shields.io/badge/Rilis-CarlNX%20v0.9.1%20BETA-brightgreen?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="CarlNX v0.9.1 BETA">
  </a>
</p>

</div>

---

> [!WARNING]
> **Peringatan Legal & Anti-Pembajakan (Strictly BYOA)**
> - CarlNX **TIDAK** menyertakan maupun menautkan file game berhak cipta, *crack*, atau versi bajakan.
> - Gunakan **salinan asli yang kamu miliki secara legal** dari **Grand Theft Auto: San Andreas (PC klasik)**.
> - Panduan ini hanya menjelaskan cara menemukan, menyalin, dan (bila perlu) melakukan *downgrade* file game milikmu sendiri ke **PC v1.0** bersih agar bisa dijalankan CarlNX di Nintendo Switch.

---

## 📋 Cek Cepat: Kamu Punya Versi yang Mana?

Sebelum mulai, pastikan dulu edisi GTA: San Andreas yang kamu punya:

| Edisi Game | Perlu Downgrade? | Cara yang Disarankan |
| :--- | :---: | :--- |
| **DVD / CD Ritel Klasik (v1.0)** | ❌ **Tidak** | Langsung salin folder → masukkan ke CarlNX Installer |
| **DVD / CD Ritel Klasik (v1.01 atau v2.0)** | ✅ **Ya** | Salin folder → *downgrade* pakai **Jetpack Downgrader** |
| **Steam (Edisi Klasik)** | ✅ **Ya** | Salin folder → *downgrade* pakai **Jetpack Downgrader** |
| **Rockstar Games Launcher (Edisi Klasik)** | ✅ **Ya** | Salin folder → *downgrade* pakai **Jetpack Downgrader** |
| **The Definitive Edition (Unreal Engine)** | 🚫 **Tidak Didukung** | Tidak bisa dipakai di CarlNX |
| **Android / iOS / PS2 / Xbox** | 🚫 **Tidak Didukung** | Hanya file **PC v1.0 klasik** yang didukung |

> [!TIP]
> **Cara cepat membedakan Steam/RGL vs. DVD Klasik:**
> - **Steam / Rockstar Games Launcher:** File utama game biasanya bernama **`gta-sa.exe`** (pakai **tanda hubung `-`**).
> - **DVD Ritel v1.0 / v1.01 / v2.0:** File utama game biasanya bernama **`gta_sa.exe`** (pakai **garis bawah `_`**).

---

## 🧰 Persiapan Awal

1. **PC Windows** (Windows 7 ke atas).
   - *Jetpack Downgrader membutuhkan **.NET Framework 4.8** (sudah tersedia di Windows 10/11 modern).*
   - *Pengguna Linux / macOS: Proses downgrade bisa dilakukan lewat VM Windows, Wine/CrossOver, atau pinjam PC Windows sekali saja.*
2. Sisa ruang kosong sekitar **~10 GB** sementara di PC (untuk membuat salinan kerja terpisah tanpa merusak folder game asli).
3. Game **GTA: San Andreas (PC klasik)** legal yang sudah terinstal.
4. *(Jika perlu downgrade)* [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) — *downgrader* open-source berbasis *patch* (lisensi MIT) khusus salinan legal.
5. **microSD** Nintendo Switch (**A2**, disarankan format **FAT32** untuk kecepatan *loading* dan stabilitas HorizonOS) serta *card reader* USB ke PC.

---

## Langkah 1: Temukan Folder Game di PC

Pilih sesuai platform/versi yang kamu pakai:

### Opsi A — DVD / CD Ritel (v1.0, v1.01, atau v2.0)
1. Instal game dari kepingan DVD/CD aslimu seperti biasa.
2. Klik kanan ikon pintasan (*shortcut*) **GTA: San Andreas** di Desktop (atau Start Menu) → pilih **Open file location**.
   - *Tips: Jika dari Start Menu yang terbuka masih berupa folder pintasan, klik kanan pintasan tersebut sekali lagi → **Open file location**.*
3. Di dalamnya akan terlihat folder `anim`, `audio`, `data`, `models`, `movies`, dan `text`.

### Opsi B — Steam (Edisi Klasik)
1. Buka **Steam** → masuk ke **Library**.
2. Klik kanan **Grand Theft Auto: San Andreas** → **Manage** → **Browse local files**.
   - *(Atau: klik kanan → **Properties** → **Installed Files** → **Browse**.)*
3. Windows Explorer akan membuka folder game.
   - Lokasi default Windows 64-bit:
     ```text
     C:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto San Andreas\
     ```

### Opsi C — Rockstar Games Launcher (RGL / RGS)
1. Buka **Rockstar Games Launcher** → klik **Settings** (pojok kanan atas).
2. Di bawah **My installed games**, klik **Grand Theft Auto: San Andreas**.
3. Di sebelah **View installation folder**, klik **Open**.
   - Lokasi default biasanya di:
     ```text
     C:\Program Files\Rockstar Games\Grand Theft Auto San Andreas\
     ```
     *(atau di dalam `C:\Program Files\Rockstar Games\Games\` jika memakai folder library `Games`).*

---

## Langkah 2: Buat Salinan Kerja Terpisah (Wajib!)

> [!IMPORTANT]
> **Jangan pernah melakukan downgrade langsung di folder asli Steam / Rockstar Games Launcher!**
> Menyalin dulu menjaga instalasi PC tetap aman dan mencegah *auto-update* atau *verify* Steam/RGL menimpa ulang file v1.0 milikmu.

1. Buat folder baru di luar `Program Files`, misalnya:
   ```text
   C:\GTA_SA_Dump\
   ```
   *(Menaruh di luar `C:\Program Files` mencegah error izin tulis/permission di Windows.)*
2. Masuk ke folder game dari Langkah 1, tekan **`Ctrl + A`** (pilih semua) lalu **`Ctrl + C`** (salin).
3. Buka `C:\GTA_SA_Dump\` lalu tekan **`Ctrl + V`** (tempel).
4. Tunggu sampai proses penyalinan selesai 100% (ukuran penuh PC klasik biasanya lebih dari `3,5 GB`).

Mulai langkah berikutnya, **cukup otak-atik `C:\GTA_SA_Dump\` saja** — biarkan folder aslinya tetap utuh!

---

## Langkah 3: Downgrade ke PC v1.0 (Lewati Jika Sudah DVD v1.0)

Kalau kepingan DVD/CD kamu **memang sudah bersih v1.0**, langsung lompat ke **Langkah 4**.

Untuk **Steam**, **Rockstar Games Launcher**, **DVD v2.0**, atau **DVD v1.01**:

1. Unduh rilis terbaru **Jetpack Downgrader** dari GitHub resminya:
   - [**Zalexanninev15/Jetpack-Downgrader Releases**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)
2. Ekstrak file arsipnya ke folder baru (misalnya `C:\JetpackDowngrader\`), lalu jalankan **`app.exe`**.
   - *Opsional:* Ubah bahasa antarmuka lewat ikon bahasa (tersedia Inggris / Rusia).
3. **Stage 1 (Pilih Folder Game):**
   - Buka Stage 1 (atau tekan `Ctrl + O`) lalu arahkan ke **salinan kerja**: **`C:\GTA_SA_Dump\`** *(JANGAN pilih folder asli Steam/RGL!)*.
   - Biarkan centang pengaturan yang direkomendasikan tetap aktif.
4. **Stage 2 (Modifikasi) — JANGAN DICENTANG!**
   - **Lewati semua mod tambahan** di sini. Pastikan tidak ada mod yang dicentang agar hasil *dump* benar-benar **PC v1.0 murni (vanilla)** dan stabil di CarlNX.
5. **Stage 3 (Unduh Patch & Downgrade):**
   - Buka Stage 3 (atau tekan `Ctrl + S`).
   - Jika file *patch* belum ada, klik **Download patches** terlebih dahulu dan tunggu hingga selesai.
   - Setelah itu klik **Downgrade**!
6. Tunggu jendela konsol selesai tanpa error hingga muncul pemberitahuan berhasil.
   - *Tips: Jika muncul error, pastikan folder `C:\GTA_SA_Dump\` ada di luar `Program Files`, tidak berisi mod, dan tekan `F12` bila perlu mengulang proses.*

---

## Langkah 4: Cek Kelengkapan File PC v1.0

Sebelum menyalin ke microSD Switch, pastikan isi `C:\GTA_SA_Dump\` sudah lengkap:

| Folder / File | Status | Keterangan |
| :--- | :---: | :--- |
| `anim/` | **Wajib** | Animasi karakter & gameplay |
| `audio/` | **Wajib** | Berisi `CONFIG/`, `SFX/`, dan `streams/` |
| `data/` | **Wajib** | Tabel game, peta, `script/main.scm`, `script/SCRIPT.IMG` |
| `models/` | **Wajib** | `gta3.img`, `gta_int.img`, `cutscene.img`, `player.img`, `coll/`, `txd/` |
| `text/` | **Wajib** | Teks subtitle & menu (misalnya `american.gxt`) |
| `movies/` | *Opsional* | `Logo.mpg` dan `GTAtitles.mpg` (diputar langsung lewat `pl_mpeg`; aman dilewati) |

### Pastikan Ada 16 File di `audio/streams/`
Buka `C:\GTA_SA_Dump\audio\streams\` lalu pastikan **ke-16 file** berikut lengkap (file yang kurang bisa bikin suara radio bisu atau ditolak installer):

```text
AA   ADVERTS   AMBIENCE   BEATS   CH   CO   CR   CUTSCENE
DS   HC        MH         MR      NJ   RE   RG   TK
```

> [!NOTE]
> - Installer mensyaratkan folder **`audio`** saja berukuran **`>= 2.4 GB`**. Jika lebih kecil, biasanya itu versi RIP yang audionya tidak lengkap.
> - **File `gta_sa.exe` TIDAK perlu disalin ke microSD Switch** — CarlNX berjalan *native* memakai `gta_sa.nro`. Simpan `gta_sa.exe` cukup di folder PC `C:\GTA_SA_Dump\` agar CarlNX Installer bisa memvalidasi versinya.

---

## Langkah 5: Salin ke microSD Nintendo Switch

Colokkan microSD Switch ke PC (pakai *card reader* jauh lebih cepat dan aman dibanding transfer nirkabel). Pilih salah satu cara:

### Cara A: PC GUI Installer (Paling Disarankan untuk Pemula)
1. Unduh **`CarlNX_v0.8.1_BETA.zip`** dari [rilis `v0.8.1`](https://github.com/Holymagi/CarlNX/releases) dan ekstrak **`CarlNX_Installer_v0.8.1_win64.zip`** *(biarkan folder `_internal/` tetap satu folder dengan `CarlNX_Installer.exe`)*.
2. Jalankan **`CarlNX_Installer.exe`** (mendukung bahasa **EN / ID**).
3. Pilih folder sumber **`C:\GTA_SA_Dump\`** dan folder tujuan **`sdmc:/switch/CarlNX/`** di microSD kamu.
   - *Tips: Installer otomatis memeriksa PC v1.0 & ke-16 file `audio/streams` tanpa mengubah folder PC aslimu.*
4. Setelah proses salin selesai, unduh **`gta_sa.nro`** terbaru dari [**CarlNX `v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1), lalu timpa ke `sdmc:/switch/CarlNX/gta_sa.nro`.

### Cara B: Salin Manual
Salin folder berikut dari `C:\GTA_SA_Dump\` ke `sdmc:/switch/CarlNX/`:
- `anim/`
- `audio/`
- `data/`
- `models/`
- `text/`
- `movies/` *(opsional)*

Lalu taruh file **`gta_sa.nro`** dari [rilis CarlNX terbaru](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) ke dalam `sdmc:/switch/CarlNX/`.

Susunan folder akhir di microSD:

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro
├── anim/
├── audio/
├── data/
├── models/
├── movies/       (opsional)
└── text/
```

---

## Langkah 6: Jalankan CarlNX dengan Benar di Switch

1. *Eject* microSD dengan aman dari PC dan pasang kembali ke Nintendo Switch.
2. Masuk ke **Atmosphère CFW**.
3. **Tahan tombol `R`** saat membuka game apa pun yang terinstal untuk masuk ke Homebrew Menu lewat **Title Takeover (Full RAM)**.
   - ⚠️ **Jangan buka CarlNX lewat Album (Applet Mode)** — memorinya tidak cukup dan tidak didukung.
4. Buka **CarlNX** dan tunggu layar **Boot Check** memeriksa file game.
   - Semua file wajib harus bertuliskan **`OK`** warna putih!
5. *(Opsional)* Folder sementara `C:\GTA_SA_Dump\` di PC baru boleh dihapus setelah game dipastikan lancar di Switch — atau simpan saja sebagai *backup* bersih untuk update/mod berikutnya.

---

## ❓ FAQ Masalah Umum (Pemula)

- **Kenapa di folder game saya ada folder *Unreal Engine* / `Gameface`?**
  Berarti yang terinstal adalah **GTA: San Andreas – The Definitive Edition**. CarlNX hanya mendukung **versi PC klasik**.
- **Muncul kotak kuning `CAUTION : BOOT ERROR 01` disertai bunyi beep `1710 Hz`!**
  Ada file wajib yang bertuliskan merah **`MISSING`** (contohnya `MODELS/GTA3.IMG`). Salin ulang file tersebut dari `C:\GTA_SA_Dump\` ke `sdmc:/switch/CarlNX/` dan pastikan transfer ke microSD tidak terputus.
- **Steam / Rockstar Games Launcher error setelah di-downgrade!**
  Itu terjadi kalau kamu melakukan *downgrade* langsung di folder asli. Klik **Verify integrity of game files** di Steam / RGL untuk mengembalikan instalasi PC, lalu buat salinan ke `C:\GTA_SA_Dump\` dulu sebelum di-*downgrade* ulang.
- **Jetpack Downgrader gagal dibuka atau error *permission*.**
  Pastikan **.NET Framework 4.8** terpasang, unduh dari [GitHub resmi Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases), dan taruh folder `C:\GTA_SA_Dump\` di **luar** `C:\Program Files`.
- **Suara radio atau dialog misi tidak terdengar.**
  Periksa `sdmc:/switch/CarlNX/audio/streams/` dan pastikan seluruh 16 file (`AA` sampai `TK`) ada dan tidak rusak.
- **Game crash / memori penuh saat baru dibuka.**
  Pastikan selalu memakai **Title Takeover** (tahan **`R`** saat membuka judul game), bukan Album / Applet Mode.
- **Masih bingung atau butuh bantuan?**
  Kirimkan `sdmc:/switch/CarlNX/user/carlnx.log` (dan `carlnx_install.log` jika pakai installer) ke [Discord CarlNX](https://discord.gg/zmZqHVWUhZ). Dukungan *troubleshooting* hanya diberikan untuk file PC v1.0 bersih dan legal.

---

<div align="center">
  <a href="README_ID.md">← Kembali ke README Utama</a> •
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">Unduh CarlNX v0.9.1 BETA</a> •
  <a href="https://discord.gg/zmZqHVWUhZ">Bantuan Discord</a>
</div>
