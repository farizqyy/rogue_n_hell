# Hasil Pemeriksaan — rogue_n_hell

Bahasa: C++17 · GUI: raylib 5.5

## Pemenuhan Soal

| No | Soal | Syarat | Status | Bukti di Kode |
|---|---|---|---|---|
| 1 | 1a | Minimal 6 class domain | Ada | `Dungeon.hpp`, `Tile.hpp`, `Player.hpp`, `PetRock.hpp`, `Chest.hpp`, `Item.hpp`, `StatusEffect.hpp` |
| 2 | 1a | Relasi asosiasi | Ada | `Viewport.hpp`: `buildViewport(const GameController&, ...)`; `GameController.cpp`: `openChest(Player&, Chest&)` |
| 3 | 1a | Relasi agregasi | Ada | `ScoreBoard.hpp`: `store_` adalah `IScoreStore&`; `AppContext.hpp`: referensi ke controller/board/stats |
| 4 | 1a | Relasi komposisi | Ada | `GameController.cpp`: `buildFloor` membuat `unique_ptr<Dungeon>`; `Dungeon.hpp`: `vector<unique_ptr<Entity>>` |
| 5 | 1b | Minimal 3 prinsip SOLID | Ada | D: `ScoreBoard` → `IScoreStore`; I: `IUsable`/`IGameObserver`; S: `InputValidator`; O: `Item`/`StatusEffect`/`BulletPattern`; L: `IScreen`/`IScoreStore` |
| 6 | 1b | Prinsip SOLID konsisten | Lemah | `Viewport.cpp`: `cellForEntity` memakai `dynamic_cast`; `GameController.cpp`: `dynamic_cast<PetRock*>`, `dynamic_cast<Chest*>`, `dynamic_cast<Player*>` |
| 7 | 2a | Encapsulation | Ada | `Entity.hpp`: `hp_`, `pos_` private, akses `takeDamage()`; `Dungeon.hpp`: `tiles_` private |
| 8 | 2a | Inheritance | Ada | `Entity.hpp` → `Player.hpp`, `PetRock.hpp`, `Chest.hpp`; `Item.hpp` → `Potion.hpp`, `Scroll.hpp` |
| 9 | 2a | Polymorphism dijalankan | Ada | `GameController.cpp`: `useItem` memanggil `item->use(me)` lewat `shared_ptr<Item>`; `applyStatuses` memanggil `status->modifyMove` |
| 10 | 2b | Minimal 1 abstract class | Ada | `Item.hpp`: `use()` dari `IUsable`; `Achievement.hpp`: `handle() = 0`, `reset() = 0`; `BulletPattern.hpp` |
| 11 | 2b | Minimal 1 interface | Ada | `IUsable.hpp`: `use() = 0`; `IGameObserver.hpp`: `onEvent() = 0`; `IScoreStore.hpp`; `ICanvas.hpp` |
| 12 | 2b | Exception handling pada input | Ada | `InputValidator.cpp`: `validateName` melempar `InvalidInputException`; `MenuScreen.cpp`: `validationMessage` menampilkan pesan |
| 13 | 2b | Exception handling pada proses utama | Ada | `FileScoreStore.cpp`: `ScoreFileException`; `GameOverScreen.cpp`: `saveScore` try-catch; `main.cpp` menangkap `GameException` |
| 14 | 2b | Collection untuk data dinamis | Ada | `Dungeon.hpp`: `vector<Tile>`, `vector<unique_ptr<Entity>>`; `GameController.hpp`: `deque<string>`; `StatsTracker.cpp`: `map` |
| 15 | 3a | Minimal 3 form/layar GUI | Ada | `MenuScreen.cpp`, `GameScreen.cpp`, `GameOverScreen.cpp`, `LeaderboardScreen.cpp`; dikelola `ScreenManager.cpp` |
| 16 | 3a | Tata letak rapi dan konsisten | Ada | `Theme.cpp`: `window`, `panel`, `button`, `background`; `Palette.cpp`: konstanta warna bersama |
| 17 | 3a | Validasi input di GUI | Ada | `MenuScreen.cpp`: `validationMessage` menampilkan galat, border merah, `activate` menolak Start tidak valid |
| 18 | 3b | Event handling terhubung ke class OOP | Ada | `MenuScreen.cpp`: `onStart` memanggil `controller.startRun`; `GameScreen.cpp`: `update` memanggil `controller.update`/`useItem` |
| 19 | 3b | Handler tanpa logika bisnis | Ada | `GameScreen.cpp`: `update` hanya meneruskan dt, vektor gerak, dan indeks item. Catatan: orkestrasi skor ada di konstruktor `GameOverScreen`, bukan handler; bisa dinilai `Lemah` bila ditafsirkan luas |

## Pemenuhan CPMK

| CPMK | Status | Keterangan / Saran |
|---|---|---|
| 1001, 1002 | Ada | `CMakeLists.txt` memakai cabang `MSVC`/`UNIX`; raylib dan miniaudio lintas platform. Catatan: build baru diverifikasi di Linux, Windows/Arch belum diuji. |
| 1001–1003 | Ada | `GameController.cpp`: BFS `firstStepToward` dipakai `followWithPetRock` untuk navigasi Pet Rock. |
| 1003 | Ada | Ada 22 executable tes di `tests/` dan `ctest` dijalankan; seluruh 22 tes lulus. |
| 901–903 | Belum | Tidak ada fitur keamanan jaringan/infrastruktur TI. Perlu dikonfirmasi ke dosen apakah CPMK ini wajib untuk proyek game. |

## Masalah yang Ditemukan

1. `Viewport.cpp::cellForEntity` menentukan glyph lewat `dynamic_cast`, dan `buildViewportAt` mengecualikan `Player`/`PetRock` secara khusus. Setiap subclass entity baru memaksa perubahan kode lama, sehingga klaim SOLID konsisten (OCP) tidak bertahan penuh.
2. Pengecekan tipe juga tersebar di controller: `GameController.cpp::followWithPetRock` memakai `dynamic_cast<PetRock*>`, `openChestsOnContact` memakai `dynamic_cast<Chest*>`, dan `extractPlayer` memakai `dynamic_cast<Player*>`.
3. Logika penyimpanan skor masih berada di `GameOverScreen::saveScore` dan pemuatan board di `MenuScreen::reloadLeaderboard`; ini bukan handler, tetapi masih orkestrasi di layer UI.
4. `GameController::startRun()` dan `placeChests()` masih membuat `Potion`/`Scroll` secara konkret, sehingga OCP untuk item belum sepenuhnya bersih.
5. `Entity` bukan abstract class lagi setelah sistem turn-based dihapus. Abstract class tetap tersedia di `Item`, `StatusEffect`, `Achievement`, dan `BulletPattern`.
6. Klaim multi-platform belum diverifikasi. `Display.cpp` memakai deklarasi GLFW langsung dan `README.md` menyatakan build Arch/Windows belum dicoba; bukti eksekusi hanya ada untuk Linux.

## Yang Masih Perlu Dikerjakan

1. Hilangkan rantai `dynamic_cast` di `Viewport.cpp::cellForEntity` dengan method virtual pada `Entity` (misalnya `glyph()` dan `color()`), lalu pindahkan penanganan khusus `PetRock`/`Chest` dari `GameController` ke perilaku entity agar subclass baru tidak mengubah kode lama.
2. Pindahkan orkestrasi skor dari `GameOverScreen`/`MenuScreen` ke service atau controller.
3. Ganti pembuatan `Potion`/`Scroll` konkret dengan factory/registry item.
4. Uji build di Windows atau Arch, atau lengkapi dokumentasi bahwa verifikasi multi-platform masih terbatas pada Linux.
5. Konfirmasi CPMK 901–903 ke dosen. Bila wajib, tambahkan fitur yang menyelidiki atau mengevaluasi keamanan jaringan/infrastruktur TI.
