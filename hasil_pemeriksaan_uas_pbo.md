# Hasil Pemeriksaan — rogue_n_hell

Bahasa: C++17 · GUI: raylib 5.5

## Pemenuhan Soal

| No | Soal | Syarat | Status | Bukti di Kode |
|---|---|---|---|---|
| 1 | 1a | Minimal 6 class domain | Ada | `Dungeon`, `Tile`, `Player`, `PetRock`, `Chest`, `Item`, `StatusEffect` |
| 2 | 1a | Relasi asosiasi | Ada | `Viewport.hpp`: `buildViewport(GameController&)`; `GameController.cpp`: `openChest(Player&, Chest&)` |
| 3 | 1a | Relasi agregasi | Ada | `ScoreBoard.hpp`: `IScoreStore& store_`; `AppContext.hpp`: referensi controller/board/stats |
| 4 | 1a | Relasi komposisi | Ada | `GameController.cpp`: `unique_ptr<Dungeon>`; `Dungeon.hpp`: `vector<unique_ptr<Entity>>` |
| 5 | 1b | Minimal 3 prinsip SOLID | Ada | `ScoreBoard`/`IScoreStore` (D); `IUsable` (I); `InputValidator` (S); `BulletPattern` (O) |
| 6 | 1b | Prinsip SOLID konsisten | Lemah | `Viewport.cpp` dan `GameController.cpp` memakai `dynamic_cast`; `main.cpp` factory `switch` |
| 7 | 2a | Encapsulation | Ada | `Entity.hpp`: private `hp_`, `pos_`; `Dungeon.hpp`: private `tiles_` |
| 8 | 2a | Inheritance | Ada | `Entity` → `Player`/`PetRock`/`Chest`; `Item` → `Potion`/`Scroll` |
| 9 | 2a | Polymorphism dijalankan | Ada | `useItem` memanggil `item->use`; `applyStatuses` memanggil `status->modifyMove` |
| 10 | 2b | Minimal 1 abstract class | Ada | `Item`, `Achievement`, `BulletPattern` memiliki method pure virtual |
| 11 | 2b | Minimal 1 interface | Ada | `IUsable`, `IGameObserver`, `IScoreStore`, `ICanvas` adalah interface murni |
| 12 | 2b | Exception handling pada input | Ada | `InputValidator::validateName` melempar; `MenuScreen::validationMessage` menampilkan pesan |
| 13 | 2b | Exception handling proses utama | Ada | `FileScoreStore` melempar; `GameOverScreen::saveScore` dan `main` menangkap |
| 14 | 2b | Collection untuk data dinamis | Ada | `vector`, `deque`, `map`, `optional`, `unique_ptr`, `shared_ptr` |
| 15 | 3a | Minimal 3 form/layar GUI | Ada | `MenuScreen`, `GameScreen`, `GameOverScreen`, `LeaderboardScreen` |
| 16 | 3a | Tata letak rapi dan konsisten | Ada | `Theme` dan `Palette` menyediakan layout serta warna bersama |
| 17 | 3a | Validasi input di GUI | Ada | `MenuScreen::validationMessage` menampilkan error dan menonaktifkan Start |
| 18 | 3b | Event handling terhubung ke class OOP | Ada | `MenuScreen::onStart` memanggil `startRun`; `GameScreen::update` memanggil controller |
| 19 | 3b | Handler tanpa logika bisnis | Ada | `GameScreen::update` meneruskan input; `GameOverScreen::activate` hanya navigasi |

## Pemenuhan CPMK

| CPMK | Status | Keterangan / Saran |
|---|---|---|
| 1001, 1002 | Ada | `CMakeLists.txt` memakai cabang MSVC/UNIX; build diverifikasi hanya di Linux. |
| 1001–1003 | Ada | BFS `firstStepToward` dipakai `followWithPetRock` untuk navigasi Pet Rock. |
| 1003 | Ada | Ada 22 executable CTest dan seluruhnya lulus. |
| 901–903 | Belum | Tidak ada fitur keamanan jaringan; perlu konfirmasi dosen. |

## Masalah yang Ditemukan

1. `Viewport.cpp::cellForEntity` dan `GameController.cpp` masih memakai `dynamic_cast` untuk membedakan tipe entity, sehingga OCP belum konsisten penuh.
2. `GameController::startRun` dan `placeChests` masih membuat `Potion`/`Scroll` konkret, bukan lewat factory item.
3. Orkestrasi penyimpanan skor masih berada di `GameOverScreen::saveScore` dan `MenuScreen::reloadLeaderboard`, bukan service terpisah.
4. Klaim multi-platform belum diverifikasi; build dan eksekusi baru diuji di Linux, sementara Windows/Arch belum dicoba.
5. CPMK 901–903 tidak terpenuhi karena proyek tidak memiliki fitur keamanan jaringan atau infrastruktur TI.

## Yang Masih Perlu Dikerjakan

1. Ganti `dynamic_cast` di `Viewport.cpp` dan `GameController.cpp` dengan method virtual atau registry glyph.
2. Ganti pembuatan `Potion`/`Scroll` konkret dengan factory/registry item.
3. Pindahkan orkestrasi skor dari layar ke service atau controller.
4. Uji build di Windows atau Arch untuk memvalidasi klaim multi-platform.
5. Konfirmasi CPMK 901–903 ke dosen; bila wajib, tambahkan fitur keamanan jaringan.
