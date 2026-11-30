# Rogue n Hell

**Roguelike bullet hell real-time** dengan antarmuka grafis 960×680. Proyek UAS Pemrograman Berorientasi Objek, ditulis dengan C++17, CMake, [raylib](https://github.com/raysan5/raylib) 5.5, dan miniaudio.

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?logo=cmake&logoColor=white)
![raylib](https://img.shields.io/badge/GUI-raylib%205.5-000000)
![tests](https://img.shields.io/badge/tests-23%2F23-brightgreen)

> Dokumentasi arsitektur, diagram kelas, SOLID, pola desain, dan pemetaan rubrik lengkap: **[DOKUMENTASI_KODE.md](DOKUMENTASI_KODE.md)**.

## Daftar Isi

- [Ringkasan Fitur](#ringkasan-fitur)
- [Cara Bermain](#cara-bermain)
- [Build dan Jalankan](#build-dan-jalankan)
- [Audit Keamanan](#audit-keamanan)
- [CI Lintas Platform](#ci-lintas-platform)
- [Struktur dan Arsitektur](#struktur-dan-arsitektur)
- [Pemetaan Rubrik](#pemetaan-rubrik)
- [Pengujian](#pengujian)

## Ringkasan Fitur

| Fitur | Keterangan |
|---|---|
| Peta prosedural | Labirin deterministik dari seed; seed sama menghasilkan run sama |
| Gerak real-time | Collision lingkaran, corner assist, dan i-frame 0,35 detik setelah terkena peluru |
| Pola peluru | Rain, Sweep, Spiral, dan Cross dengan kesulitan yang naik per lantai |
| Damage besar | HP 1.000.000, peluru 20.000–80.000 acak, Potion memulihkan 400.000 |
| Umpan balik hit | Camera shake, border merah, dan angka damage merah yang melayang; besar efek mengikuti damage |
| Pet Rock | Mengikuti pemain dengan BFS dan gerak halus di posisi body |
| Peti dan zona aman | 1–3 peti per ruang loot, berisi Potion dan kadang Wobbly Scroll |
| Item dan status | Inventory 1–9, Hiccups, Overconfident, bonus skor |
| Progresi | Turun lewat tangga `>`, skor per langkah/lantai/item, penalti saat tertembak |
| Papan skor | 10 besar tersimpan di `scores.txt`, tampil di menu dan layar leaderboard |
| GUI | 4 layar: Menu, Game, Game Over, Leaderboard, dengan tema Frutiger Aero |

## Cara Bermain

Jelajahi lantai berbentuk labirin, hindari peluru, buka peti, dan turun lewat tangga `>`.

| Tombol | Fungsi |
|---|---|
| `W A S D` atau panah | Bergerak |
| `1`–`9` | Pakai item pada slot tersebut |
| `Esc` | Akhiri run lalu kembali ke menu |

Di menu: ketik langsung di kolom Nama/Seed, `Tab` atau panah atas/bawah untuk pindah kolom, kiri/kanan untuk mengganti kesulitan, `Enter` untuk memilih tombol. Tombol juga bisa diklik dengan mouse.

Di dalam permainan, `Esc` mengakhiri run dan kembali ke menu; skor run itu tetap dicatat dan hasil simpannya (skor tersimpan atau gagal) dilaporkan di menu. Di menu, `Esc` menutup aplikasi.

- Nama: 3–16 karakter, hanya huruf, angka, dan spasi.
- Seed: angka maksimal 9 digit; kosongkan untuk acak.
- Legenda peta: `@` pemain, `*` peluru, `o` Pet Rock, `C` peti, `>` tangga, blok abu-biru `██` tembok, latar hijau limau zona aman.
- Inventory maksimal 9 item; bila penuh, peti tidak bisa dibuka.
- Skor tersimpan di `scores.txt` pada direktori kerja.

Tema tampilan: Frutiger Aero — panel kaca dan kontrol gel, peta digosok sebagai akuarium (dinding gel, lantai bergrid bercahaya, gelembung naik melewati viewport, peluru seperti bola berkilau), kesulitan sebagai segmented control, dan blok statistik run di HUD. Warna teks UI dan warna entitas adalah dua set token terpisah: teks memakai `theme::kTextMuted` / `kTextDanger` / `kTextAccent` / `kTextDisabled`, sedangkan isi dunia memakai `theme::kWall` dan warna entitas di `src/ui/Palette.cpp`. Widget kaca/gel ada di `src/ui/Theme.cpp` dan teks memakai font Lato di `assets/fonts/` (fallback ke font raylib bila tidak ditemukan). Tes menjaga kontras teks, batas chroma, aturan bahwa label UI tidak boleh memakai warna entitas, dan tata letak semua layar.

## Build dan Jalankan

Prasyarat: compiler C++17, CMake 3.16+, git, dan koneksi internet saat konfigurasi pertama (raylib dan miniaudio diunduh otomatis). Jendela grafis membutuhkan display; tanpa display game menampilkan pesan galat dan keluar dengan kode 1.

### Arch Linux

```bash
sudo pacman -S --needed base-devel cmake git libx11 libxrandr libxinerama libxcursor libxi mesa
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/rogue_n_hell
```

### Debian/Ubuntu

```bash
sudo apt install build-essential cmake git libx11-dev libxrandr-dev \
  libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/rogue_n_hell
```

### Windows

Buka *Developer PowerShell for VS* (MSVC) atau terminal MinGW dengan CMake dan git terpasang.

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\rogue_n_hell.exe     # MSVC
.\build\rogue_n_hell.exe             # MinGW (single-config)
```

Tidak perlu paket tambahan; raylib memakai OpenGL bawaan Windows. raylib dibangun tanpa modul audio bawaannya agar tidak bentrok dengan miniaudio.

Jalankan executable dari root repo agar `assets/fonts/Lato-Regular.ttf` ditemukan, atau dari direktori lain: font dicari dari direktori kerja, dari `../assets/` dan `../../assets/`, lalu dari direktori executable lewat `GetApplicationDirectory()`, dan build CMake menyalin `assets/fonts/` ke samping executable. Bila file tidak ada, canvas otomatis memakai font default raylib tanpa crash.

## Audit Keamanan

```bash
./build/rogue_n_hell --security-audit
```

Berjalan tanpa jendela dan memeriksa `scores.txt`:

| Pemeriksaan | Isi |
|---|---|
| `score-path` | Berkas tidak ada atau berkas reguler; symlink dan direktori ditolak |
| `score-format` | `FileScoreStore::loadStrict()` berhasil bila berkas ada (mode ketat: berkas rusak tetap gagal) |
| `score-permissions` | POSIX: tidak group/world writable; Windows: not applicable |
| `input-validation` | Nama kosong dan seed non-angka ditolak |
| `network-mode` | Lolos hanya bila `ROGUE_N_HELL_NETWORK` kosong atau `offline` |

Kode keluar `0` bila semua lolos, `1` bila ada yang gagal. Audit bersifat offline: tidak ada layanan jaringan remote.

Audit memakai mode pembacaan yang **ketat** (`loadStrict()`): satu baris rusak saja sudah menggagalkan `score-format`. Permainan sendiri memakai mode **toleran** (`load()`): baris yang tak terbaca dilewati, papan skor tetap jalan, dan hasil simpan skor dilaporkan di menu.

## CI Lintas Platform

Workflow [`.github/workflows/ci.yml`](.github/workflows/ci.yml) menjalankan matriks tiga sistem:

| Runner | Build | Tes |
|---|---|---|
| `ubuntu-latest` | `cmake --build build --config Release -j4` | `xvfb-run -a ctest --test-dir build --output-on-failure` |
| `windows-latest` | `cmake --build build --config Release -j4` | `ctest --test-dir build -C Release --output-on-failure -E "platform\|scores"` |
| `macos-latest` | `cmake --build build --config Release -j4` | `ctest --test-dir build -C Release --output-on-failure -E platform` |

Tes `platform` membutuhkan display sehingga hanya dijalankan di Linux (di bawah Xvfb); `nodisplay` hanya didaftarkan di Linux/BSD. Setiap job juga menjalankan `--security-audit`.

## Struktur dan Arsitektur

```text
src/core/        model domain (tanpa UI): entity, item, skor, pabrik item
src/controller/  GameController, InputValidator, ScoreService, SecurityAudit
src/ui/          layar, ICanvas, InputFrame, Palette, Theme, Viewport
src/platform/    RaylibCanvas, RaylibInput, Display (satu-satunya kode raylib)
src/audio/       MiniaudioPlayer (satu-satunya kode miniaudio)
assets/fonts/    font Lato Regular (OFL) untuk teks GUI
src/main.cpp     perakitan objek dan registry layar
tests/           satu executable per test_*.cpp + RecordingCanvas
music/           folder lagu BGM
.github/         workflow CI lintas platform
```

Aliran dependensi satu arah:

```text
platform  →  ui  →  controller  →  core
audio     →  core
```

`core` dan `controller` tidak bergantung pada raylib. `ui` hanya mengenal `ICanvas` dan `InputFrame`; `platform` mengimplementasikannya dengan raylib (Dependency Inversion), sehingga layar bisa diuji tanpa jendela. Handler UI tipis: membaca input, memanggil satu method controller/service, lalu memperbarui tampilan.

## Pemetaan Rubrik

### Kelas domain (minimal 6)

`Dungeon`, `Tile`, `Entity`, `Player`, `PetRock`, `Chest`, `Item`, `Potion`, `Scroll`, `StatusEffect`, `Hiccups`, `Overconfident`, `Achievement`, `WallBumper`, `BulletField`, `BulletPattern`, `StatsTracker`, `ScoreBoard`, `ItemFactory`.

### Relasi antar kelas

| Relasi | Contoh |
|---|---|
| Asosiasi | `Viewport::buildViewport(const GameController&)`; `GameController::openChest(Player&, Chest&)` |
| Agregasi | `ScoreBoard` meminjam `IScoreStore&`; `AppContext` meminjam controller, board, score service, stats |
| Komposisi | `Dungeon` memiliki `Tile` dan `vector<unique_ptr<Entity>>`; `GameController` memiliki `unique_ptr<Dungeon>`, `BulletField`, `ItemFactory` |

### Prinsip OOP

| Prinsip | Bukti |
|---|---|
| Enkapsulasi | `Entity` menyimpan `hp_`/`pos_` private; `Dungeon` menyimpan grid dan entity private |
| Inheritance | `Entity` → `Player`, `PetRock`, `Chest`; `Item` → `Potion`, `Scroll`; `StatusEffect` → `Hiccups`, `Overconfident`; `Achievement` → `WallBumper`; `BulletPattern` → Rain/Sweep/Spiral/Cross |
| Polimorfisme | `Entity::glyph()`, `Item::use()`, `StatusEffect::modifyMove()`, `IGameObserver::onEvent()`, `BulletPattern::update()`, `IScreen::draw()` dipanggil lewat tipe dasar |

### Kelas abstrak dan interface

- Kelas abstrak: `Entity` (`glyph()`/`color()`), `Item`, `StatusEffect`, `Achievement`, `BulletPattern`.
- Interface: `IUsable`, `IGameObserver`, `IScoreStore`, `ICanvas`, `IMusicPlayer`.

### SOLID

| Prinsip | Penerapan |
|---|---|
| S | `InputValidator` hanya validasi; `DungeonGenerator` hanya peta; `Viewport` hanya grid; `ScoreService` hanya orkestrasi skor; `SecurityAudit` hanya audit |
| O | Item baru cukup didaftarkan ke `ItemFactory`; layar dan pola peluru memakai registry, bukan `switch` per subclass |
| L | Semua `IScoreStore` bisa dipakai `ScoreBoard`; semua `IScreen` bisa dikelola `ScreenManager`; semua `Entity` bisa disimpan `Dungeon` |
| I | Interface kecil: `IUsable` satu method, `IGameObserver`, `IScoreStore`, `ICanvas` |
| D | `ScoreBoard` bergantung pada `IScoreStore`; layar bergantung pada `GameController`/`ICanvas`; `main` memakai `IMusicPlayer` |

### Pola desain

- **Observer** — `GameController` memancarkan `GameEvent` ke `IGameObserver` (`StatsTracker`, `Achievement`).
- **Template Method** — `Achievement::onEvent()` final memanggil `handle()`/`reset()`.
- **Factory/Registry** — `ItemFactory`, registry layar di `main.cpp`, registry pola di `BulletPatterns.cpp`.
- **Null Object** — `NullMusicPlayer` saat `music/` kosong.
- **Adapter** — `RaylibCanvas`, `MiniaudioPlayer`.
- **Facade** — `GameController` sebagai satu pintu masuk logika game.

### Exception handling

Hierarki `GameException` (turunan `std::runtime_error`): `InvalidInputException`, `InvalidMoveException`, `ScoreFileException`. Layar menangkapnya dan menampilkan pesan, bukan crash. `ScoreBoard::add()` transaksional: bila penyimpanan gagal, papan lama tetap utuh.

### Koleksi STL

`std::vector` (tile, entity, inventory, papan skor), `std::deque` (log), `std::map` (statistik dan registry), `std::optional` (seed), `std::unique_ptr` dan `std::shared_ptr` (kepemilikan).

### GUI dan validasi

- Layar: `MenuScreen`, `GameScreen`, `GameOverScreen`, `LeaderboardScreen`, dikelola `ScreenManager`.
- Validasi: `InputValidator::validateName` dan `parseSeed`; tombol Start diredupkan dan diberi border merah selama input tidak valid.

## Pengujian

**23 executable uji**, dijalankan dengan `ctest`:

```text
smoke · seed · dungeon · generator · entities · status_items · controller
extras · scores · music · bullets · security · viewport · canvas · theme
screenmanager · gamescreen · menuscreen · gameover · leaderboard
player · platform · nodisplay
```

- Layar (`screenmanager`, `gamescreen`, `menuscreen`, `gameover`, `leaderboard`) diuji dengan `RecordingCanvas`, kanvas palsu tanpa jendela.
- `security` menguji `SecurityAudit`: path, format, izin, validasi input, mode jaringan.
- `dungeon` menguji move `Dungeon`, `removeEntity`, dan konsistensi daftar entity bertipe.
- `platform` menggambar layar nyata ke jendela tersembunyi; butuh display dan melaporkan SKIP bila tidak ada.
- `nodisplay` memastikan game tanpa display keluar dengan kode 1 dan pesan galat.

Status: **23/23 lulus** (GCC 13, Linux). CI GitHub Actions hijau di `ubuntu-latest`, `windows-latest`, dan `macos-latest`; Windows melewati tes `scores` karena kendala runtime MSVC.
