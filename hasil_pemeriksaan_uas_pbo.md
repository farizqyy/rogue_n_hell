# Hasil Pemeriksaan — rogue_n_hell

Bahasa: C++17 · GUI: raylib 5.5

## Pemenuhan Soal

| No | Soal | Syarat | Status | Bukti di Kode |
|---|---|---|---|---|
| 1 | 1a | Minimal 6 class domain | Ada | `Dungeon`, `Tile`, `Entity`, `Player`, `Chest`, `Item`, `BulletField` |
| 2 | 1a | Relasi asosiasi | Ada | `GameController.hpp`: `FortuneTeller fortuneTeller_`, `DungeonGenerator generator_`; `openChest(Player&, Chest&)` |
| 3 | 1a | Relasi agregasi | Ada | `ScoreBoard.hpp`: `IScoreStore& store_`; `AppContext.hpp`: `ScoreService& scores` |
| 4 | 1a | Relasi komposisi | Ada | `Dungeon.hpp`: `vector<unique_ptr<Entity>>`; `GameController.hpp`: `unique_ptr<Dungeon>` |
| 5 | 1b | Minimal 3 prinsip SOLID | Ada | `InputValidator` (S), `ItemFactory` (O), `IScoreStore` (D), `ICanvas` (I) |
| 6 | 1b | Prinsip SOLID konsisten | Ada | `Entity::glyph()/color()/drawnAtBody()`; `Dungeon::addChest`; `ItemFactory`; registry layar/pola; tanpa `dynamic_cast` |
| 7 | 2a | Encapsulation | Ada | `Entity.hpp`: private `hp_`, `pos_`; `Dungeon.hpp`: private `tiles_`, `entities_` |
| 8 | 2a | Inheritance | Ada | `Player`, `PetRock`, `Chest` turunan `Entity`; `Potion`, `Scroll` turunan `Item` |
| 9 | 2a | Polymorphism dijalankan | Ada | `GameController::useItem` memanggil `Item::use`; `Viewport` memanggil `Entity::glyph` |
| 10 | 2b | Minimal 1 abstract class | Ada | `IUsable.hpp`: `use() = 0`; `BulletPattern.hpp`: `update() = 0`; `Entity.hpp`: `glyph() = 0` |
| 11 | 2b | Minimal 1 interface | Ada | `IUsable`, `IGameObserver`, `IScoreStore`, `ICanvas` seluruhnya pure virtual |
| 12 | 2b | Exception handling pada input | Ada | `InputValidator::validateName` melempar; `MenuScreen::validationMessage` menampilkan pesan |
| 13 | 2b | Exception handling proses utama | Ada | `ScoreService::record` melempar; `GameOverScreen::saveScore` dan `main` menangkap |
| 14 | 2b | Collection untuk data dinamis | Ada | `Dungeon.hpp` `vector<unique_ptr<Entity>>`; `GameController.hpp` `deque<string>`; `ItemFactory` `map` |
| 15 | 3a | Minimal 3 form/layar GUI | Ada | `MenuScreen`, `GameScreen`, `GameOverScreen`, `LeaderboardScreen` |
| 16 | 3a | Tata letak rapi dan konsisten | Ada | `Theme` menyediakan widget dan layout; `Palette` menyediakan warna bersama |
| 17 | 3a | Validasi input di GUI | Ada | `MenuScreen::validationMessage` menampilkan error dan menonaktifkan Start |
| 18 | 3b | Event handling terhubung ke class OOP | Ada | `MenuScreen::onStart` memanggil `startRun`; `GameScreen::update` memanggil `GameController::update` |
| 19 | 3b | Handler tanpa logika bisnis | Ada | `GameScreen::update` meneruskan input; `GameOverScreen::activate` hanya navigasi layar |

## Pemenuhan CPMK

| CPMK | Status | Keterangan / Saran |
|---|---|---|
| 1001, 1002 | Lemah | `CMakeLists.txt` punya cabang MSVC/UNIX dan CI matriks Linux/Windows/macOS ada, tetapi job CI belum dijalankan; build nyata baru diverifikasi di Linux. |
| 1001–1003 | Ada | BFS `firstStepToward` dipakai `followWithPetRock` untuk navigasi Pet Rock. |
| 1003 | Ada | Ada 23 executable CTest dan seluruhnya lulus, termasuk `security`, `viewport`, dan `nodisplay`. |
| 901–903 | Ada | `SecurityAudit` offline memeriksa path, format, izin berkas, validasi input, dan mode jaringan; tanpa layanan remote. |

## Masalah yang Ditemukan

1. Klaim multi-platform belum terbukti: `.github/workflows/ci.yml` sudah ada, tetapi belum pernah dijalankan sehingga Windows/macOS belum terverifikasi.
2. `main.cpp` masih memakai `switch` atas `ScreenId` di factory layar; menambah layar berarti mengubah kode lama.
3. `MenuScreen` dan `LeaderboardScreen` masih memanggil `ScoreBoard::reload()` untuk tampilan, meski penyimpanan sudah dipusatkan di `ScoreService`.
4. CPMK 901–903 dipenuhi sebagai audit keamanan offline; tidak ada layanan jaringan remote yang benar-benar diaudit.

## Yang Masih Perlu Dikerjakan

1. Push repositori dan pastikan job CI Linux, Windows, dan macOS hijau; setelah itu ubah CPMK 1001/1002 menjadi `Ada`.
2. Konfirmasi ke dosen apakah audit keamanan offline diterima untuk CPMK 901–903; bila tidak, tambahkan layanan jaringan loopback-only terpisah.
3. Bila ingin menghapus `switch` factory layar, ganti dengan registry `ScreenId` ke pembuat layar.
