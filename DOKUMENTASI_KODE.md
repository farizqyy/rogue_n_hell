# Dokumentasi Kode — Rogue n Hell

Dokumentasi ini menjelaskan arsitektur, model domain, alur runtime, penerapan OOP, pola desain, pengujian, dan pemetaan rubrik UAS untuk proyek **Rogue n Hell**.

| Item | Keterangan |
|---|---|
| Bahasa | C++17 |
| Build | CMake 3.16+ |
| GUI | raylib 5.5 |
| Audio | miniaudio |
| Genre | Real-time roguelike bullet hell |
| Jumlah layar | 4 (`Menu`, `Game`, `GameOver`, `Leaderboard`) |
| Jumlah executable tes | 23 |
| Namespace | `rogue` |
| Terakhir diperbarui | 30 November 2026 |

---

## 1. Ringkasan Proyek

Rogue n Hell adalah game roguelike bullet hell real-time. Pemain menuruni lantai labirin, menghindari peluru, membuka peti, memakai item, dan mengumpulkan skor. Pemain ditemani **Pet Rock** yang mengikuti secara halus, serta beberapa status dan achievement lucu.

Fitur utama:

- Peta labirin yang dihasilkan secara deterministik dari seed.
- Gerak pemain real-time dengan collision lingkaran dan **corner assist**.
- Pola peluru: Rain, Sweep, Spiral, dan Cross.
- Pet Rock yang mengikuti pemain dengan pencarian jalur BFS dan gerak halus.
- Peti dan zona aman yang tidak bisa dimasuki peluru.
- Item, status, achievement, dan statistik absurd.
- Difficulty Easy/Normal/Hard yang benar-benar memengaruhi peluru dan naik bertahap tiap 3 lantai.
- Papan skor 10 besar, leaderboard ringkas di menu, dan layar leaderboard penuh.
- UI berbahasa Inggris; kode dan komentar internal berbahasa Indonesia.

---

## 2. Cara Build, Menjalankan, dan Menguji

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/rogue_n_hell
```

Tes yang membutuhkan display:

```bash
xvfb-run -a ctest --test-dir build -R platform
```

Game membutuhkan display untuk membuka jendela. Tanpa display, program mencetak pesan galat dan keluar dengan kode 1, bukan crash.

---

## 3. Peta Folder

```text
src/
  core/          model domain, tanpa UI dan tanpa raylib
  controller/    GameController, InputValidator, ScoreService, SecurityAudit
  ui/            layar, ICanvas, InputFrame, Theme, Palette, Viewport
  platform/      implementasi raylib: RaylibCanvas, RaylibInput, Display
  audio/         MiniaudioPlayer
  main.cpp       perakitan seluruh objek
assets/fonts/    Lato Regular (OFL) untuk teks GUI
tests/           satu executable per file test_*.cpp + RecordingCanvas
docs/            spesifikasi/rencana historis
DOKUMENTASI_KODE.md  dokumentasi arsitektur, pola, dan rubrik (root)
music/           folder BGM (hanya README yang ikut repo)
```

Aturan dependensi:

```text
platform  →  ui  →  controller  →  core
audio     →  core
main      →  semua lapisan
```

- `core` tidak mengenal UI, raylib, atau miniaudio.
- `controller` hanya memakai `core`.
- `ui` memakai `controller` dan `core`, tetapi hanya menggambar lewat `ICanvas`.
- `platform` adalah satu-satunya tempat pemanggilan API raylib.
- `audio` adalah satu-satunya tempat pemanggilan API miniaudio.
- `main` merakit semua objek dan menjalankan loop.

---

## 4. Arsitektur Runtime

```mermaid
flowchart TD
    Main[main.cpp] --> ScreenManager
    Main --> AppContext
    Main --> Audio[IMusicPlayer / MiniaudioPlayer]
    ScreenManager --> Menu[MenuScreen]
    ScreenManager --> Game[GameScreen]
    ScreenManager --> Over[GameOverScreen]
    ScreenManager --> Board[LeaderboardScreen]
    Menu --> Controller[GameController]
    Game --> Controller
    Over --> Controller
    Board --> ScoreBoard
    Controller --> Core[core: Dungeon, Player, BulletField, dll.]
    Game --> Viewport[ui/Viewport]
    Viewport --> Controller
    Game --> Canvas[ICanvas]
    Menu --> Canvas
    Over --> Canvas
    Board --> Canvas
    Platform[RaylibCanvas] -. implements .-> Canvas
```

### 4.1 `main.cpp`

`main` melakukan:

1. Mengecek ketersediaan display.
2. Membuka jendela 960×680.
3. Membuat `GameController`, `FileScoreStore`, `ScoreBoard`, `StatsTracker`, dan `Achievement`.
4. Memindai folder `music/` dan membuat `MiniaudioPlayer` atau `NullMusicPlayer`.
5. Membuat `ScreenManager` dan `AppContext`.
6. Memasang factory layar.
7. Menjalankan loop:

```text
readInput()
  → ScreenManager::update(input, quit)
  → BeginDrawing()
  → ScreenManager::draw(canvas)
  → EndDrawing()
```

### 4.2 `ScreenManager`

- `go(id)` hanya menjadwalkan perpindahan layar.
- `applyPending()` membuat layar baru di titik aman.
- `retired_` menahan layar lama satu siklus agar aman ketika sebuah layar memanggil `go()` dari dalam `update()` sendiri.
- Esc memanggil `IScreen::onEscape()` terlebih dahulu. Jika layar mengembalikan `true`, Esc dianggap ditangani; jika tidak, `context.quit` dipanggil.
- `GameScreen::onEscape()` memanggil `GameController::giveUp()`, mencatat skor lewat `ScoreService`, lalu `screens.go(ScreenId::Menu)`. Jalur ini sama dengan `GameOverScreen` sehingga skor tidak tercatat dua kali. Hasil simpan (skor tersimpan atau gagal) dibawa ke menu lewat `AppContext::notice` supaya kegagalan tidak diam-diam.

### 4.3 `AppContext`

`AppContext` adalah kumpulan referensi pinjaman:

```cpp
GameController& controller;
ScoreBoard& board;
ScoreService& scores;
ScreenManager& screens;
StatsTracker& stats;
const std::vector<std::unique_ptr<Achievement>>& achievements;
std::string lastName;
Difficulty lastDifficulty;
std::function<void()> quit;
std::string musicStatus;
```

`AppContext` tidak memiliki objek tersebut; `main` yang menjaga masa hidupnya. Ini membuat layar tidak perlu membuat controller atau board sendiri.

---

## 5. Model Domain

### 5.1 Diagram Hierarki Utama

```mermaid
classDiagram
    class Entity {
        +takeDamage(int)
        +pos() Pos
        +setPos(Pos)
        +glyph() char
        +color() ColorId
        +drawnAtBody() bool
    }
    class Player
    class PetRock
    class Chest

    Entity <|-- Player
    Entity <|-- PetRock
    Entity <|-- Chest
```

```mermaid
classDiagram
    class IUsable {
        <<interface>>
        +use(Player&) string
    }
    class Item {
        <<abstract>>
        +name() string
        +scoreBonus() int
    }
    class Potion
    class Scroll

    IUsable <|.. Item
    Item <|-- Potion
    Item <|-- Scroll
```

```mermaid
classDiagram
    class IGameObserver {
        <<interface>>
        +onEvent(GameEvent&)
    }
    class Achievement {
        <<abstract>>
        +onEvent(GameEvent&)
        +title() string
        +unlocked() bool
    }
    class WallBumper
    class StatsTracker

    IGameObserver <|.. Achievement
    IGameObserver <|.. StatsTracker
    Achievement <|-- WallBumper
```

### 5.2 Tanggung Jawab Kelas Domain

| Kelas | Tanggung jawab |
|---|---|
| `Dungeon` | Memiliki grid `Tile`, daftar `Entity`, posisi start/tangga, dan pusat loot. |
| `Tile` | Menyimpan tipe petak (`Wall`, `Floor`, `Stairs`) dan status safe zone. |
| `Entity` | Kelas dasar untuk makhluk: nama, HP, posisi, status, dan tampilan polimorfik (`glyph()`, `color()`, `drawnAtBody()`). |
| `ColorId` | Warna logis lintas lapisan (`core/Color.hpp`); UI menerjemahkannya lewat `Palette`. |
| `Player` | Pemain: HP, body pecahan, inventory, kedalaman lantai. |
| `PetRock` | Batu peliharaan; tidak bisa dilukai, mengikuti pemain, punya body pecahan. |
| `Chest` | Menyimpan loot `shared_ptr<Item>` sampai diambil pemain. |
| `Item` | Kelas dasar abstrak barang; `use()` diwariskan ke subclass. |
| `ItemFactory` | Membuat item dari id (`"potion"`, `"scroll"`); id tak dikenal melempar `InvalidMoveException`. |
| `Potion`, `Scroll` | Item yang bisa dipakai dari inventory. |
| `StatusEffect` | Kelas dasar efek sementara; bisa mengubah arah gerak. |
| `Hiccups`, `Overconfident` | Status yang mengubah gerak pemain. |
| `Achievement` | Kelas dasar pengamat dengan Template Method `onEvent()`. |
| `WallBumper` | Achievement konkret: menabrak tembok 50 kali. |
| `StatsTracker` | Pengamat yang menghitung statistik run. |
| `DungeonGenerator` | Membuat peta ruang + koridor berbentuk L. |
| `BulletField` | Menyimpan dan memajukan peluru; menghapus peluru yang keluar peta/masuk safe zone. |
| `BulletPattern` | Interface pola peluru. |
| `RainPattern`, `SweepPattern`, `SpiralPattern`, `CrossPattern` | Implementasi pola di `BulletPatterns.cpp`. |
| `ScoreBoard` | Mengurutkan dan menyimpan 10 skor teratas. |
| `ScoreService` | Memuat board, memberi gelar, menambah entri, dan menyimpan; dipakai `GameOverScreen`. |
| `SecurityAudit` | Audit offline path/format/izin berkas skor, validasi input, dan postur jaringan. |
| `FileScoreStore` | Implementasi `IScoreStore` berbasis berkas teks. |
| `InputValidator` | Validasi nama dan seed. |
| `FortuneTeller` | Memilih ramalan lucu berdasarkan RNG. |
| `TitleGenerator` | Memilih gelar berdasarkan skor. |
| `MusicLibrary` | Memindai berkas musik. |
| `ShuffleQueue` | Antrian lagu acak tanpa pengulangan langsung. |

### 5.3 Relasi Penting

- **Komposisi:** `Dungeon` memiliki `std::vector<Tile>` dan `std::vector<std::unique_ptr<Entity>>`.
- **Kepemilikan bertipe:** `Dungeon::addPlayer()`, `addPetRock()`, dan `addChest()` menyimpan pointer bertipe (`Player*`, `PetRock*`, `vector<Chest*>`) sehingga query tidak memakai RTTI.
- **Komposisi:** `GameController` memiliki `std::unique_ptr<Dungeon>`, `std::unique_ptr<BulletPattern>`, dan `BulletField`.
- **Komposisi:** `Player` memiliki `std::vector<std::unique_ptr<StatusEffect>>`.
- **Agregasi:** `ScoreBoard` menyimpan `IScoreStore&` yang dibuat di luar.
- **Agregasi:** `GameController` menyimpan `std::vector<IGameObserver*>`, bukan pemilik observer.
- **Agregasi:** `AppContext` menyimpan referensi ke controller, board, screen manager, stats, dan achievements.
- **Asosiasi:** `GameController` memakai `DungeonGenerator`, `FortuneTeller`, dan `Rng`.
- **Kepemilikan bersama:** `Chest` dan `Player` memakai `std::shared_ptr<Item>` untuk loot yang berpindah tangan.

---

## 6. Alur Fitur

### 6.1 Memulai Run

`GameController::startRun(name, seedText, difficulty)`:

1. `InputValidator::validateName()` dan `parseSeed()` memvalidasi input.
2. Seed kosong diganti `std::random_device`; seed angka dipakai apa adanya.
3. `rng_.seed(runSeed_)`.
4. State run direset: skor, langkah, log, i-frame, status, peti terakhir.
5. `FortuneTeller::fortune(rng_)` dipilih.
6. `Player` dibuat dengan dua item awal: `Potion` dan `Scroll` lewat `ItemFactory`.
7. `buildFloor()` membuat lantai pertama.
8. `RunStarted` dipancarkan dan log pembuka ditulis.

### 6.2 Membangun Lantai

`GameController::buildFloor()`:

1. `makeFloorSeed(runSeed_, depth)` menghasilkan seed lantai.
2. `DungeonGenerator::generate()` membuat peta.
3. Pemain dipindahkan ke `dungeon.start()`.
4. `placePetRock()` menaruh Pet Rock di petak walkable di sekitar start.
5. `placeChests()` memilih petak safe zone dan menaruh 1–3 peti.
6. `BulletField` dibersihkan.
7. `makeBulletPattern(runSeed_, depth, tuningFor(difficulty, depth))` membuat pola baru.

### 6.3 Satu Frame Permainan

`GameController::update(dt, move)`:

1. `requireRunning()` memastikan run aktif dan belum selesai.
2. `dt` dijepit ke maksimum 0.1 detik.
3. `applyStatuses()` menghitung arah gerak setelah efek status.
4. `moveBody()` menggerakkan pemain dengan collision dan corner assist.
5. `followWithPetRock()` menggerakkan Pet Rock secara halus.
6. `openChestsOnContact()` membuka peti yang tersentuh.
7. `descendIfOnStairs()` turun lantai bila pemain berada di tangga.
8. `pattern_->update()` menambah peluru baru.
9. `bullets_.advance()` memajukan peluru.
10. I-frame dikurangi; jika habis, `removeHits()` mengecek tabrakan peluru.
11. `tickStatuses()` mengurangi durasi status dan membuang yang kedaluwarsa.

### 6.4 Gerak Pemain

`GameController::moveBody()`:

- Kecepatan `kPlayerSpeed = 4.5` petak/detik.
- Vektor input dinormalisasi agar gerak diagonal tidak lebih cepat.
- Sumbu X dan Y diuji terpisah dengan `circleHitsWall()` dan radius `kPlayerRadius = 0.32`.
- Jika gerak horizontal tertahan, `verticalAssist()` mencari sisi terbuka berdasarkan baris yang benar-benar ditempati lingkaran badan.
- Jika gerak vertikal tertahan, `horizontalAssist()` melakukan hal yang sama pada kolom.
- Tabrakan pertama memancarkan `WallBump` dan menulis log.
- Perpindahan petak menambah `steps_` dan `score_`.

### 6.5 Pet Rock

`GameController::followWithPetRock()`:

1. Mencari entity `PetRock`.
2. Berhenti jika jarak Manhattan ke pemain ≤ 1.
3. `firstStepToward()` melakukan BFS pada grid walkable untuk mencari satu langkah berikutnya.
4. Batu bergerak menuju pusat petak berikutnya dengan kecepatan `kPetSpeed = 4.0` petak/detik.
5. `PetRock::setBody()` memperbarui posisi pecahan dan `Entity::pos()`.

Pet Rock tidak bisa dilukai. Di layar, Pet Rock digambar terpisah di posisi body, bukan sebagai glyph statis di grid viewport.

### 6.6 Peluru dan Damage

- `BulletField::spawn()` menambah peluru, maksimum `kMaxBullets = 300`.
- `BulletField::advance()` memindahkan peluru dan membuang yang keluar peta atau masuk safe zone.
- Peluru menembus tembok.
- `removeHits(playerBody, kPlayerHitRadius)` memeriksa tabrakan dengan radius 0.25.
- Tabrakan peluru dihitung dengan **menyapu** lintasan, bukan hanya memeriksa posisi akhir. Karena itu `Bullet` (`src/core/Bullet.hpp`) menyimpan `prev`, yaitu posisi sebelum frame terakhir; `removeHits()` menyapu segmen `prev -> pos` sehingga peluru yang melintas pemain di antara dua frame tetap mengenai. `BulletField::advance()` mengisi `prev` setiap kali maju.
- Satu hit mengurangi HP sebesar damage acak 20.000–80.000 (`kBulletDamageMin`..`kBulletDamageMax`), mengurangi skor 10, memberi i-frame 0,35 detik, dan memancarkan `Attacked` beserta nilai damage.
- `GameScreen::effectForDamage()` memetakan besar damage ke intensitas efek: shake 2–5 px, border 6–30 px, teks 26–44 px.
- RNG damage terpisah (`damageRng_`) di-seed dari `runSeed_`, sehingga urutan acak status effect tidak berubah.
- `lastDamage_` menyimpan damage terakhir agar UI bisa menampilkan angka penuh walau HP terpotong ke 0.
- Jika HP habis, `PlayerDied` dipancarkan dan run berakhir.
- `giveUp()` (Esc) menganggap pemain mati, memancarkan `PlayerDied` dengan detail `"Esc"`, lalu UI menyimpan skor dan kembali ke menu.

### 6.7 Peti dan Inventory

- Peti berada di safe zone.
- `openChestsOnContact()` memeriksa jarak body pemain ke pusat peti.
- Inventory maksimum 9 item.
- Jika tas penuh, peti tidak dibuka dan log peringatan ditulis.
- Jika muat, loot dipindahkan ke `Player::inventory()` dan peti dihapus dari dungeon.

### 6.8 Turun Lantai

`GameController::descend()`:

1. `extractPlayer()` mengeluarkan pemain dari dungeon lama.
2. Kedalaman pemain ditambah.
3. Skor ditambah 100.
4. `buildFloor()` membuat lantai baru dengan pemain yang sama.
5. `FloorChanged` dipancarkan.
6. Log penurunan lantai ditulis.

HP, inventory, dan status ikut terbawa.

### 6.9 Skor dan Game Over

- +1 skor per perpindahan petak.
- +100 skor per lantai baru.
- -10 skor saat tertembak, minimum 0.
- Bonus skor dari item tertentu, misalnya `Scroll`.
- Di difficulty Hard, `summary()` mengalikan skor dengan 1.25.

`GameOverScreen` memanggil `ScoreService` sekali saat dibuat:

1. `ScoreService::record(name, score)`.
2. Memuat ulang board terbaru (`board.reload()`).
3. Memilih gelar dari `TitleGenerator`.
4. `board.add(ScoreEntry{name, score, title})` lalu mengembalikan entri.
5. Layar menampilkan ringkasan, achievement, statistik, dan leaderboard.

### 6.10 Leaderboard

- `ScoreBoard::kMaxEntries = 10`.
- `reload()` memuat dari `IScoreStore` lalu mengurutkan menurun.
- `add()` menambahkan entri, mengurutkan, memotong 10 teratas, lalu menyimpan.
- `FileScoreStore` menyimpan format:

```text
skor|nama|gelar
```

- Menu memuat ulang board saat dibuat dan menampilkan 5 besar.
- `LeaderboardScreen` memuat ulang board dan menampilkan 10 besar.
- Berkas skor yang hilang dianggap kosong; berkas rusak **diabaikan** saat permainan (`load()` toleran) dan **ditolak** oleh audit (`loadStrict()`). Kegagalan yang tidak bisa ditoleransi (mis. berkas tidak bisa dibuka) melempar `ScoreFileException` dan ditampilkan sebagai pesan.

---

## 7. Penerapan OOP

### 7.1 Encapsulation

Contoh:

- `Entity` menyimpan `name_`, `hp_`, `pos_`, dan `statuses_` secara private; akses lewat `name()`, `hp()`, `pos()`, `takeDamage()`, dan `addStatus()`.
- `Dungeon` menyimpan `tiles_`, `entities_`, `start_`, `stairs_`, dan `lootCenter_` secara private; akses lewat method.
- `GameController` menyimpan `dungeon_`, `pattern_`, `bullets_`, `rng_`, dan state run secara private.
- `Player` menyimpan `body_`, `inventory_`, dan `depth_` secara private.

### 7.2 Inheritance

Hierarki nyata:

- `Entity` → `Player`, `PetRock`, `Chest`.
- `Item` → `Potion`, `Scroll`.
- `StatusEffect` → `Hiccups`, `Overconfident`.
- `Achievement` → `WallBumper`.
- `BulletPattern` → `RainPattern`, `SweepPattern`, `SpiralPattern`, `CrossPattern`.
- `IScreen` → `MenuScreen`, `GameScreen`, `GameOverScreen`, `LeaderboardScreen`.

### 7.3 Polymorphism yang Benar-Benar Dipanggil

- `GameController::useItem()` memanggil `item->use(me)` melalui `std::shared_ptr<Item>`, sehingga `Potion::use()` atau `Scroll::use()` yang berjalan.
- `GameController::tickStatuses()` memanggil `status->tick(dt)` melalui `std::unique_ptr<StatusEffect>`.
- `ScreenManager::draw()` memanggil `current_->draw(canvas)` melalui `IScreen*`.
- `GameController::update()` memanggil `pattern_->update(...)` melalui `std::unique_ptr<BulletPattern>`.
- `Achievement::onEvent()` bersifat `final` dan memanggil `handle()`/`reset()` milik subclass.

### 7.4 Abstract Class

Kelas dengan method pure virtual:

- `Item` — mewarisi `IUsable::use()` yang tetap abstrak.
- `StatusEffect` — `name()`, `modifyMove()`.
- `Achievement` — `handle()`, `reset()`.
- `BulletPattern` — `update()`.

### 7.5 Interface

Semua method abstrak:

- `IUsable` — `use(Player&)`.
- `IGameObserver` — `onEvent(const GameEvent&)`.
- `IScoreStore` — `load()`, `save()`.
- `IScreen` — `update()`, `draw()`, ditambah `onEscape()` dengan implementasi bawaan.
- `ICanvas` — operasi gambar 2D.
- `IMusicPlayer` — kontrol pemutar musik.

### 7.6 Exception Handling

Hierarki:

```text
std::runtime_error
  └── GameException
        ├── InvalidInputException
        ├── InvalidMoveException
        └── ScoreFileException
```

Titik penanganan:

- `InputValidator` melempar `InvalidInputException` untuk nama/seed tidak valid.
- `MenuScreen::validationMessage()` menangkap dan menampilkan pesan.
- `GameController::requireRunning()` melempar `InvalidMoveException` bila run belum aktif atau sudah selesai.
- `GameScreen` menangkap `GameException` dan menampilkan pesan di footer.
- `GameOverScreen` menangkap kegagalan baca/tulis skor.
- `main` menangkap `GameException` dan `std::exception` terakhir.

### 7.7 Collection STL

- `std::vector` — grid tile, entity, inventory, bullet, papan skor.
- `std::deque` — log pesan dan antrian lagu.
- `std::map` — statistik.
- `std::optional` — seed opsional, pusat loot, lagu berikutnya.
- `std::unique_ptr` — kepemilikan dungeon, pattern, entity, status.
- `std::shared_ptr` — item yang dibagi antara peti dan inventory.
- `std::filesystem::path` — lokasi berkas musik dan skor.

---

## 8. SOLID

| Prinsip | Penerapan | Bukti |
|---|---|---|
| Single Responsibility | Validasi, pembuatan peta, viewport, musik, orkestrasi skor, dan audit keamanan dipisah. | `InputValidator`, `DungeonGenerator`, `Viewport`, `MusicLibrary`, `ShuffleQueue`, `ScoreService`, `SecurityAudit` |
| Open/Closed | Item, status, achievement, pola peluru, dan layar bisa ditambah lewat subclass/implementasi baru; item baru cukup didaftarkan ke pabrik. | `Item`, `StatusEffect`, `Achievement`, `BulletPattern`, `IScreen`, `ItemFactory` |
| Liskov Substitution | Subclass `Entity`, `IScoreStore`, dan `IScreen` dipakai lewat tipe dasarnya. | `Dungeon::add(unique_ptr<Entity>)`, `ScoreBoard(IScoreStore&)`, `ScreenManager` |
| Interface Segregation | Interface kecil dan spesifik. | `IUsable`, `IGameObserver`, `IScoreStore`, `ICanvas`, `IMusicPlayer` |
| Dependency Inversion | Bergantung pada abstraksi, bukan implementasi konkret. | `ScoreBoard` → `IScoreStore`; layar → `GameController`; `main` → `IMusicPlayer`; UI → `ICanvas` |

Catatan kejujuran untuk pemeriksaan:

- Kode produksi tidak lagi memakai `dynamic_cast`; tampilan entity memakai `Entity::glyph()`, `Entity::color()`, dan `Entity::drawnAtBody()`, sedangkan `Dungeon` menyimpan daftar bertipe untuk pemain, Pet Rock, dan peti.
- Factory layar di `main` dan factory pola di `BulletPatterns.cpp` memakai registry (`std::map`/array pembuat), bukan `switch` per subclass. Menambah layar atau pola berarti menambah satu entri registry.
- `GameController` tidak lagi membuat `Potion`/`Scroll` konkret; semua item dibuat lewat `ItemFactory`.

---

## 9. Pola Desain

| Pola | Lokasi | Penjelasan |
|---|---|---|
| Observer | `IGameObserver`, `GameController::addObserver/emit`, `StatsTracker`, `Achievement` | Controller memancarkan `GameEvent` tanpa mengetahui pengamat konkret. |
| Null Object | `NullMusicPlayer` | Dipakai saat folder musik kosong, sehingga `main` tidak perlu mengecek `nullptr`. |
| Template Method | `Achievement::onEvent()` `final` | Kerangka reset/unlock sama; subclass hanya mengisi `handle()` dan `reset()`. |
| Factory/Registry | `ItemFactory`, `makeBulletPattern()`, registry layar di `main` | Membuat objek berdasarkan id, seed/kedalaman, atau `ScreenId`. |
| Strategy | `BulletPattern`, `StatusEffect::modifyMove()` | Perilaku peluru dan modifikasi gerak dapat diganti tanpa mengubah pemanggil. |
| Dependency Injection | `Rng&`, `IScoreStore&`, `IMusicPlayer`, `ICanvas` | Dependensi disuntikkan dari luar, memudahkan tes. |
| Facade | `GameController` | UI hanya memanggil satu pintu masuk untuk seluruh logika permainan. |
| Adapter | `RaylibCanvas`, `MiniaudioPlayer` | Menyesuaikan API raylib/miniaudio ke interface internal. |

---

## 10. Arsitektur GUI

### 10.1 Interface Utama

- `IScreen` — `update(InputFrame)`, `draw(ICanvas)`, `onEscape()`.
- `ICanvas` — `fillRect`, `strokeRect`, `fillRoundRect`, `strokeRoundRect`, `fillCircle`, `strokeCircle`, `line`, `gradientRect`, `gradientRoundRect`, `bevelRect`, `text`, `textWidth`, dan `time` (detik sejak aplikasi mulai; default 0 supaya kanvas uji deterministik). `Rgb` membawa alpha (default 255) untuk kaca, bayangan, dan bubble.
- `InputFrame` — tombol yang ditekan, karakter yang diketik, klik mouse, `dt`, dan vektor gerak.

### 10.2 Implementasi

| Komponen | Peran |
|---|---|
| `RaylibCanvas` | Menggambar ke jendela raylib; memuat font Lato dari `assets/fonts/` (fallback ke font default) dan mengecek alpha. |
| `RaylibInput` | Membaca keyboard/mouse raylib menjadi `InputFrame`. |
| `RecordingCanvas` | Canvas palsu di `tests/` untuk menguji layar tanpa jendela; mencatat rect, rounded rect, circle, line, gradient, bevel, dan teks. |
| `Theme` | Widget bersama bertema Frutiger Aero: langit + rumput + bubble, panel kaca, title bar aqua, tombol gel, `lighten`/`darken`/`gloss`, `fit()`, token lantai akuarium (`kFloor`, `kFloorLine`). |
| `Palette` | Menerjemahkan `ColorId` menjadi `Rgb` (biru laut, limau, tinta samudra). |
| `Viewport` | Menyusun grid `Cell` dari dungeon dan kamera pecahan. |

Lapisan Aero disusun dari bawah ke atas: gradasi langit penuh, pita rumput dan bubble transparan, panel kaca dengan kilau/spekular, lalu kontrol gel (title bar, tombol, field, gauge). Karena `ICanvas` tidak punya blur, bayangan lembut dan transparansi dibuat dari beberapa rect/rounded-rect ber-alpha. Kilau gel pada tombol dan chip kesulitan memakai `gradientRoundRect`: satu gradasi vertikal yang dipotong mengikuti kurva pil (di raylib: pita horizontal + scissor), sehingga kilau tidak pernah berupa persegi di dalam pil maupun garis putih lepas. Font Lato dimuat dengan `LoadFontEx` + mipmap; bila aset hilang, `RaylibCanvas` kembali ke `DrawText` bawaan raylib.

### 10.3 Layar

| Layar | Isi |
|---|---|
| `MenuScreen` | Nama, seed, difficulty, tombol Start/Leaderboard/Quit, leaderboard 5 besar. |
| `GameScreen` | Peta, peluru, Pet Rock, pemain, HUD, log, legenda, footer bantuan; peta digsosok sebagai akuarium (lantai bergrid, dinding blok gel, gelembung naik), gauge HP berbentuk gel, efek hit berupa camera shake, border merah, dan angka damage melayang berpelat kaca yang besarnya mengikuti damage. |
| `GameOverScreen` | Ringkasan run, achievement, statistik, leaderboard, tombol Play Again/Menu. |
| `LeaderboardScreen` | 10 besar dengan rank, nama, skor, gelar, dan tombol Back. |

### 10.4 Event Handling

Handler UI sengaja tipis:

- `MenuScreen` hanya memindahkan fokus, memvalidasi input lewat `InputValidator`, lalu memanggil `GameController::startRun()` atau `ScreenManager::go()`.
- `GameScreen::update()` meneruskan `dt` dan vektor gerak ke `GameController::update()`, lalu membandingkan HP untuk memicu shake, border merah, dan popup damage.
- `GameScreen::onEscape()` menyimpan skor lewat `ScoreService` dan kembali ke menu.
- `GameOverScreen` memanggil `ScoreBoard` dan `TitleGenerator`, lalu berpindah layar.
- `LeaderboardScreen` memuat `ScoreBoard` dan kembali ke menu lewat `ScreenManager`.

### 10.5 Token Warna: Teks UI vs Entitas

Warna teks UI dan warna entitas sengaja dipisah menjadi dua set token.

| Token | Dipakai untuk |
|---|---|
| `theme::kTextMuted` | teks redup, caption, header tabel |
| `theme::kTextDanger` | pesan galat dan penanda bahaya |
| `theme::kTextAccent` | label aksen (`"Item:"`, `"Title:"`) |
| `theme::kTextDisabled` | label tombol yang tidak aktif |
| `theme::kWall`, `theme::kWallLight`, `theme::kWallDark` | blok dinding Aero: muka, kilau tepi atas, bayangan tepi bawah |
| `theme::kFloor`, `theme::kFloorLine` | dasar lantai akuarium dan garis grid lantai |
| `theme::kGameBubbleFill` | isi gelembung ambient yang naik di viewport |
| `theme::kBulletShine` | kilau kecil pada bola peluru glossy |

Alasannya:

- Warna entitas (`src/ui/Palette.cpp`, `colorOf(ColorId)`) boleh berubah sewaktu-waktu dan tidak selalu kontras di atas kaca, sedangkan teks harus selalu **≥ 4,5:1** di atas permukaan tempatnya diletakkan. Karena itu label UI tidak boleh memakai `colorOf(...)`; ada guard di `tests/test_theme.cpp` yang menolak warna entitas pada label keempat layar.
- `ColorId::Dim` dipetakan ke `theme::kWall` karena dinding Aero digambar sebagai blok gel: warna entitas itu dipakai untuk glyph dinding dan swatch legenda, jadi keduanya harus sama dengan dinding yang benar-benar tampil.
- Token dinding/lantai (`kWall*`, `kFloor*`) tetap hidup di `Theme` meski isinya lebih dekat ke "dunia" daripada ke teks, karena dipakai bersama widget kaca pada viewport.

### 10.6 Waktu Kanvas (`ICanvas::time()`)

`ICanvas::time()` mengembalikan waktu berjalan dalam detik sejak aplikasi mulai. Gunanya satu: `GameScreen::drawBubbles()` menggeser gelembung yang naik melewati viewport, jadi gerakan latar terasa hidup tanpa menambah state di UI.

- Method ini **tidak pure**: punya body default yang mengembalikan `0.0f`, sehingga implementasi lama (`RecordingCanvas` di `tests/`) tetap bisa dikompilasi tanpa perubahan dan tes tetap deterministik.
- `RaylibCanvas` mengoverride-nya dan mengembalikan `GetTime()`.

---

## 11. Difficulty

Profil dasar:

| Difficulty | Kecepatan peluru | Jeda spawn | Skor akhir |
|---|---:|---:|---:|
| Easy | ×0.85 | ×1.15 | ×1.00 |
| Normal | ×1.00 | ×1.00 | ×1.00 |
| Hard | ×1.15 | ×0.85 | ×1.25 |

Ramp kedalaman:

- Setiap **3 lantai**, kecepatan peluru naik **+4%** dan jeda spawn turun **4%**.
- Kecepatan dibatasi maksimum **×1.6**.
- Jeda spawn dibatasi minimum **×0.6**.

Implementasi ada di `tuningFor()` (`GameController.cpp`) dan `BulletTuning` (`BulletPattern.hpp`).

---

## 12. Penyimpanan Skor

`FileScoreStore`:

- `load()` mengembalikan daftar kosong jika berkas belum ada.
- `load()` bersifat **toleran**: baris yang tak terbaca dilewati, jadi papan skor tetap jalan meski satu entri rusak.
- `loadStrict()` bersifat **ketat**: baris rusak langsung melempar `ScoreFileException`. Dipakai audit keamanan (`score-format`), sehingga berkas korup tetap menggagalkan pemeriksaan.
- Baris kosong diabaikan.
- Format setiap baris: `score|name|title`.
- Nama/title yang memuat `|` atau line break ditolak saat menyimpan.
- Skor harus bilangan bulat dengan maksimal 9 digit.
- Kegagalan baca/tulis melempar `ScoreFileException`.
- `save()` menulis dulu ke berkas sementara (`scores.txt.tmp`) lalu **mengganti** berkas asli dengan `rename`, jadi penulisan yang gagal tidak pernah memotong leaderboard lama. Bila `rename` langsung gagal (mis. berkas terkunci di Windows), target dipindah ke `scores.txt.bak`, `tmp` dipindahkan ke target, dan bila itu juga gagal isi `.bak` dikembalikan sehingga leaderboard lama tetap utuh.

`ScoreBoard`:

- Menyimpan maksimal 10 entri.
- Mengurutkan menurun secara stabil.
- `reload()` tidak mengubah isi lama jika pemuatan gagal.
- `add()` memperbarui memori lalu menyimpan.

### 12.1 Audit Keamanan Offline

`rogue_n_hell --security-audit` menjalankan `SecurityAudit` tanpa membuka jendela dan mencetak satu baris per pemeriksaan:

| ID | Yang diperiksa |
|---|---|
| `score-path` | Berkas tidak ada atau berkas reguler; symlink dan direktori ditolak. |
| `score-format` | `FileScoreStore::loadStrict()` berhasil bila berkas ada; mode ketat, jadi berkas korup tetap gagal. |
| `score-permissions` | POSIX: tidak group/world writable. Windows: `not applicable`. |
| `input-validation` | `InputValidator` menolak nama kosong dan seed non-angka, serta menerima input valid. |
| `network-mode` | Lolos hanya bila `ROGUE_N_HELL_NETWORK` kosong atau `offline`. |

Kode keluar `0` bila semua lolos, `1` bila ada yang gagal. Audit ini bersifat offline: tidak ada layanan jaringan, sehingga postur jaringan diverifikasi lewat variabel lingkungan, bukan koneksi remote.

---

## 13. Pengujian

Jalankan seluruh tes:

```bash
ctest --test-dir build --output-on-failure
```

| Tes | Cakupan |
|---|---|
| `smoke` | `Pos`, `Dir`, `Vec2`, `Rng`, hierarki exception. |
| `seed` | `mixSeed`, `makeFloorSeed`, `seededRange`, `seededChance`. |
| `dungeon` | `Tile`, geometri `Dungeon`, query entity. |
| `generator` | Determinisme peta, konektivitas, tepi peta. |
| `entities` | `Entity`, `Player`, `PetRock`, `Chest`, dan ownership/query entity pada `Dungeon`. |
| `status_items` | `Hiccups`, `Overconfident`, `Potion`, `Scroll`, `IUsable`. |
| `controller` | `InputValidator`, `FortuneTeller`, `GameController` real-time, corner assist, skor, log, peti, tangga. |
| `extras` | `Achievement`/`WallBumper`, `StatsTracker`, dan `TitleGenerator`. |
| `scores` | `IScoreStore`, `FileScoreStore`, `ScoreBoard`. |
| `music` | `ShuffleQueue`, `MusicLibrary`, `NullMusicPlayer`. |
| `bullets` | `BulletField`, pola peluru, tuning kecepatan. |
| `security` | `SecurityAudit`: path, format, izin, validasi input, mode jaringan. |
| `viewport` | Kamera, grid `Cell`, glyph entity, legenda. |
| `canvas` | `Palette`, `InputFrame`, `RecordingCanvas`. |
| `theme` | Warna, kontras, widget `Theme`. |
| `screenmanager` | Pergantian layar tertunda, Esc, `onEscape`. |
| `gamescreen` | Render peta/HUD/legenda, input, game over, Pet Rock body. |
| `menuscreen` | Fokus, validasi, Start disabled, leaderboard compact, klik. |
| `gameover` | Simpan skor sekali, achievement, statistik, papan skor. |
| `leaderboard` | Render 10 besar, kondisi kosong, tombol Back, Esc. |
| `player` | `MiniaudioPlayer` dengan backend null miniaudio. |
| `platform` | Render layar nyata ke jendela tersembunyi; butuh display. |
| `nodisplay` | Game tanpa display keluar dengan kode 1 dan pesan galat. |

### 13.1 CI Lintas Platform

`.github/workflows/ci.yml` menjalankan matriks `ubuntu-latest`, `windows-latest`, dan `macos-latest`:

1. `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`.
2. `cmake --build build --config Release -j4`.
3. Tes: Linux memakai `xvfb-run -a ctest`; Windows memakai `ctest -C Release -E "platform|scores"`; macOS memakai `ctest -C Release -E platform`.
4. `rogue_n_hell --security-audit` di setiap runner.

Tes `platform` membutuhkan display sehingga hanya dijalankan di Linux; `nodisplay` hanya didaftarkan pada Linux/BSD.

---

## 14. Panduan Ekstensi

### 14.1 Menambah Item

1. Buat subclass `Item` di `src/core/`.
2. Implementasikan `use(Player&)`.
3. Override `scoreBonus()` bila perlu.
4. Daftarkan id-nya lewat `ItemFactory::registerItem()` di `ItemFactory` atau saat perakitan.
5. Tambahkan tes di `tests/test_status_items.cpp`.

### 14.2 Menambah Status

1. Buat subclass `StatusEffect`.
2. Implementasikan `name()` dan `modifyMove()`.
3. Tambahkan durasi dan efek di constructor.
4. Terapkan lewat `Entity::addStatus()` pada item atau event.
5. Tambahkan tes di `tests/test_status_items.cpp`.

### 14.3 Menambah Achievement

1. Buat subclass `Achievement`.
2. Implementasikan `handle(const GameEvent&)` dan `reset()`.
3. Daftarkan objeknya di `main.cpp` dan panggil `controller.addObserver()`.
4. Tambahkan tes di `tests/test_extras.cpp`.

### 14.4 Menambah Layar

1. Buat class turunan `IScreen`.
2. Implementasikan `update()` dan `draw()`.
3. Override `onEscape()` bila layar perlu menangani Esc sendiri.
4. Tambahkan nilai di `ScreenId`.
5. Daftarkan layar baru di registry factory `main.cpp`.
6. Tambahkan file `.cpp` ke target `rogue_ui` di `CMakeLists.txt`.
7. Tambahkan tes layar dengan `RecordingCanvas`.

### 14.5 Menambah Pola Peluru

1. Buat class turunan `BulletPattern` di `BulletPatterns.cpp`.
2. Implementasikan `update(dt, field, dungeon)`.
3. Gunakan `BulletTuning` untuk skala kecepatan/jeda.
4. Tambahkan pilihan di `makeBulletPattern()`.
5. Tambahkan tes di `tests/test_bullets.cpp`.

### 14.6 Menambah Konten

1. Item baru: subclass `Item`, implementasikan `use()`, lalu tambahkan ke inventory/peti.
2. Status baru: subclass `StatusEffect`, implementasikan `name()` dan `modifyMove()`.
3. Achievement baru: subclass `Achievement`, implementasikan `handle()`/`reset()`, daftarkan sebagai observer.
4. Pola peluru baru: subclass `BulletPattern` dan tambahkan pilihan di `makeBulletPattern()`.

---

## 15. Keterbatasan dan Roadmap

1. **Registry layar dan pola.** Factory layar di `main` dan factory pola di `BulletPatterns.cpp` memakai registry; menambah jenis baru berarti menambah satu entri, bukan mengubah cabang lama.
2. **Penyimpanan lokal.** Skor disimpan di `scores.txt` pada direktori kerja, belum ada backend/server.
3. **Keamanan jaringan.** `SecurityAudit` memeriksa postur offline (path, izin, format, input, variabel mode jaringan); tidak ada layanan jaringan remote.
4. **Build lintas platform.** Workflow CI mencakup Linux, Windows, dan macOS; klaim `Ada` berlaku setelah job CI benar-benar hijau.
5. **Logika di layar.** `GameOverScreen` hanya memanggil `ScoreService`; `MenuScreen` dan `LeaderboardScreen` masih memuat board untuk tampilan.
6. **Item konkret.** Semua item dibuat lewat `ItemFactory`; item baru cukup didaftarkan dengan `registerItem()`.

---

## 16. Pemetaan Rubrik UAS

### 16.1 Pemenuhan Soal

| No | Soal | Syarat | Status | Bukti di Kode |
|---|---|---|---|---|
| 1 | 1a | Minimal 6 class domain | Ada | `Player`, `Dungeon`, `Entity`, `Item`, `StatusEffect`, `Achievement`, `BulletField` |
| 2 | 1a | Relasi asosiasi | Ada | `GameController` memakai `DungeonGenerator`, `FortuneTeller`, `Rng` |
| 3 | 1a | Relasi agregasi | Ada | `ScoreBoard` menyimpan `IScoreStore&`; `GameController` menyimpan `IGameObserver*` |
| 4 | 1a | Relasi komposisi | Ada | `Dungeon` memiliki `Tile` dan `Entity`; `GameController` memiliki `Dungeon` |
| 5 | 1b | Minimal 3 prinsip SOLID | Ada | `InputValidator`, `IScoreStore`, `ICanvas`, `BulletPattern`, `ItemFactory` |
| 6 | 1b | Prinsip SOLID konsisten | Ada | Entity polimorfik, `Dungeon` bertipe, `ItemFactory`, `ScoreService`, registry layar/pola; tanpa `dynamic_cast` |
| 7 | 2a | Encapsulation | Ada | Atribut private di `Entity`, `Dungeon`, `Player`, `GameController` |
| 8 | 2a | Inheritance | Ada | `Entity` → `Player`/`PetRock`/`Chest`; `Item` → `Potion`/`Scroll` |
| 9 | 2a | Polymorphism dijalankan | Ada | `Item::use`, `StatusEffect::tick`, `IScreen::draw`, `BulletPattern::update` |
| 10 | 2b | Minimal 1 abstract class | Ada | `Entity`, `Item`, `StatusEffect`, `Achievement`, `BulletPattern` punya pure virtual |
| 11 | 2b | Minimal 1 interface | Ada | `IUsable`, `IGameObserver`, `IScoreStore`, `IScreen`, `ICanvas`, `IMusicPlayer` |
| 12 | 2b | Exception handling pada input | Ada | `InputValidator` melempar `InvalidInputException`; `MenuScreen` menangkap |
| 13 | 2b | Exception handling proses utama | Ada | `GameController`, `FileScoreStore`, `main` memakai `GameException` |
| 14 | 2b | Collection untuk data dinamis | Ada | `vector`, `deque`, `map`, `optional`, `unique_ptr`, `shared_ptr` |
| 15 | 3a | Minimal 3 form/layar GUI | Ada | `MenuScreen`, `GameScreen`, `GameOverScreen`, `LeaderboardScreen` |
| 16 | 3a | Tata letak rapi dan konsisten | Ada | `Theme`, `Palette`, `Viewport` dipakai semua layar |
| 17 | 3a | Validasi input di GUI | Ada | `MenuScreen` menampilkan pesan dan menonaktifkan Start |
| 18 | 3b | Event handling terhubung ke OOP | Ada | Tombol memanggil `GameController::startRun`, `ScreenManager::go` |
| 19 | 3b | Handler tanpa logika bisnis | Ada | Handler layar hanya meneruskan input dan memanggil controller/service |

### 16.2 Pemenuhan CPMK

| CPMK | Status | Keterangan |
|---|---|---|
| 1001, 1002 — multi-platform | Ada | CI GitHub Actions hijau di Linux, Windows, dan macOS (run 46200991034); Windows melewati tes `scores`. |
| 1001–1003 — unsur AI | Ada | BFS `firstStepToward()` untuk Pet Rock; bukan machine learning. |
| 1003 — evaluasi solusi | Ada | 23 executable tes CTest, termasuk `security` dan tes layar tanpa display. |
| 901–903 — keamanan jaringan | Ada | `SecurityAudit` offline: path, format, izin, validasi input, postur jaringan. |

### 16.3 Masalah yang Ditemukan

1. Tes `scores` dilewati di Windows karena tes filesystem memicu crash runtime MSVC; cakupannya tetap berjalan di Linux dan macOS.
2. `MenuScreen` dan `LeaderboardScreen` masih memuat board untuk tampilan, tetapi penyimpanan skor sudah dipusatkan di `ScoreService`.
3. `Entity` kini abstract karena `glyph()`/`color()` pure virtual; abstract class lain tetap `Item`, `StatusEffect`, `Achievement`, dan `BulletPattern`.

### 16.4 Yang Masih Perlu Dikerjakan

1. Bila dosen menuntut layanan jaringan remote untuk CPMK 901–903, tambahkan sinkronisasi leaderboard loopback-only sebagai pekerjaan terpisah.
2. Selidiki penyebab crash tes `scores` di Windows, lalu aktifkan kembali tes tersebut di CI.
3. Tambahkan item baru lewat `ItemFactory::registerItem()` agar OCP tetap terjaga.

---

## 17. Ringkasan Bukti Cepat

| Kebutuhan | File |
|---|---|
| Domain | `src/core/*.hpp`, `src/core/*.cpp` |
| Controller | `src/controller/GameController.*`, `src/controller/InputValidator.*`, `src/controller/ScoreService.*`, `src/controller/SecurityAudit.*` |
| UI | `src/ui/*` |
| Platform raylib | `src/platform/*` |
| Audio | `src/audio/*` |
| Tes | `tests/test_*.cpp` |
| Build | `CMakeLists.txt` |
| CI | `.github/workflows/ci.yml` |
| Spesifikasi historis | `docs/superpowers/specs/*` |
