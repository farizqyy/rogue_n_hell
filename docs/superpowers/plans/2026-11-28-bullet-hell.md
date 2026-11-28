# Bullet Hell Roguelike Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mengubah roguelike giliran bermusuh menjadi roguelike bullet hell real-time dengan gerak bebas, pola bullet per lantai dari seed, safe room/peti deterministik, dan tanpa musuh di dungeon.

**Architecture:** `core/` mendapat `Vec2`, helper seed, `BulletField`, dan `BulletPattern`. `Player` menyimpan posisi pecahan; `GameController::update(dt, move)` menggerakkan pemain, bullet, status, dan interaksi. `ui/Viewport` hanya menggambar terrain/entity statis; `GameScreen` menggambar pemain dan bullet di posisi piksel. `InputFrame` membawa `dt` dan vektor gerak.

**Tech Stack:** C++17, CMake 3.16+, raylib 5.5 (hanya `platform`/`main`), miniaudio 0.11.22 (tidak berubah), tes buatan sendiri `tests/check.hpp`.

**Spec:** `docs/superpowers/specs/2026-11-28-bullet-hell-design.md`

## Status Eksekusi (2026-11-29)

- Task 1-13 selesai.
- GCC: 21/21 tes lulus, tanpa warning dari `src/` atau `tests/` kita.
- Tampilan nyata (DISPLAY :0, xdotool + ImageMagick): menu, mulai run, gerak
  ditahan, skor bertambah, dan bullet di atas tembok terverifikasi.
- Clang: menunggu verifikasi build di `/tmp/build_clang`.

## Global Constraints

- `core/` dan `controller/` tidak boleh meng-include raylib/miniaudio dan tidak memakai `rand()`/`srand()`.
- `src/ui` tidak boleh meng-include raylib.
- Semua teks game ASCII dan muat di 960x680, termasuk `RecordingCanvas::charWidth = 16`.
- Tes tidak boleh butuh display. `test_platform` tetap SKIP tanpa display.
- Jangan menambah dependensi. Folder **bukan repo git**: jangan `git init`, jangan commit. Ganti langkah commit dengan mencatat progres di `.superpowers/progress-gui.md`.
- Jangan menghapus file tanpa izin. Kelas `Goblin`, `Slime`, `Ghost`, `PetRock`, `Pacifist`, `SlimeVictim` tetap ada.
- README **tidak disentuh**.
- TDD: setiap perilaku baru punya tes yang terlihat gagal (RED) sebelum implementasi.
- Build dan tes akhir: `cmake -S . -B build && cmake --build build -j8 && ctest --test-dir build`.
- Build Clang: `CXX=clang++ cmake -S . -B /tmp/build_clang && cmake --build /tmp/build_clang -j8 && ctest --test-dir /tmp/build_clang`.

## Review Focus

- Pemain menahan gerak ke dinding/koridor sempit: harus menyusur, tidak menembus tembok, tidak macet total. Tes di Task 6.
- Hitch frame (`dt` besar): pemain/bullet tidak boleh menembus tembok atau melewati petak safe room. Controller membatasi `dt` 0,1 detik. Tes di Task 6 dan Task 8.
- Bullet memasuki petak safe room: harus hilang tanpa damage, termasuk saat pemain berdiri di sana. Tes di Task 8.
- Masa kebal 1 detik: bullet saat kebal tidak mendamage dan tidak hilang; setelah 1 detik damage kembali. Tes di Task 8.
- Seed sama harus mereproduksi peta, safe room, jumlah peti, dan pola bullet; seed berbeda harus bervariasi. Tes di Task 1, 5, 7, dan 8.

---

### Task 1: Vec2 dan helper seed

**Files:**
- Modify: `src/core/Types.hpp`, `src/core/Types.cpp`
- Create: `src/core/Seed.hpp`, `src/core/Seed.cpp`
- Modify: `tests/test_smoke.cpp`
- Create: `tests/test_seed.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Produces:
  - `struct Vec2 { float x = 0.0f; float y = 0.0f; };`
  - `Vec2 operator+(Vec2, Vec2); Vec2 operator-(Vec2, Vec2); Vec2 operator*(Vec2, float);`
  - `float length(Vec2); Vec2 normalized(Vec2);`
  - `std::uint32_t mixSeed(std::uint32_t seed, std::uint32_t salt);`
  - `std::uint32_t makeFloorSeed(std::uint32_t runSeed, int depth);`
  - `int seededRange(std::uint32_t seed, std::uint32_t salt, int lo, int hi);`
  - `bool seededChance(std::uint32_t seed, std::uint32_t salt, int percent);`

- [ ] **Step 1: Tulis tes Vec2 yang gagal**

Di `tests/test_smoke.cpp`, tambah:

```cpp
void testVec2() {
  const Vec2 a{3.0f, 4.0f};
  CHECK_EQ(length(a), 5.0f);
  const Vec2 n = normalized(a);
  CHECK(std::fabs(length(n) - 1.0f) < 0.0001f);
  const Vec2 zero = normalized(Vec2{0.0f, 0.0f});
  CHECK_EQ(zero.x, 0.0f);
  CHECK_EQ(zero.y, 0.0f);
  CHECK_EQ((a + Vec2{1.0f, 2.0f}).x, 4.0f);
  CHECK_EQ((a - Vec2{1.0f, 2.0f}).y, 2.0f);
  CHECK_EQ((a * 2.0f).x, 6.0f);
}
```

Panggil `testVec2()` di `main`.

- [ ] **Step 2: Tulis tes seed yang gagal**

Buat `tests/test_seed.cpp`:

```cpp
#include <cstdint>
#include <set>

#include "check.hpp"
#include "core/Seed.hpp"

using namespace rogue;

int main() {
  CHECK_EQ(mixSeed(42u, 7u), mixSeed(42u, 7u));
  CHECK(mixSeed(42u, 7u) != mixSeed(42u, 8u));
  CHECK(mixSeed(42u, 7u) != mixSeed(43u, 7u));

  CHECK_EQ(makeFloorSeed(42u, 1), makeFloorSeed(42u, 1));
  CHECK(makeFloorSeed(42u, 1) != makeFloorSeed(42u, 2));

  for (std::uint32_t salt = 0; salt < 1000; ++salt) {
    const int v = seededRange(42u, salt, 1, 3);
    CHECK(v >= 1 && v <= 3);
  }
  CHECK_EQ(seededRange(42u, 1u, 5, 5), 5);

  int yes = 0;
  for (std::uint32_t salt = 0; salt < 1000; ++salt) {
    CHECK(!seededChance(42u, salt, 0));
    CHECK(seededChance(42u, salt, 100));
    if (seededChance(42u, salt, 30)) ++yes;
  }
  CHECK(yes >= 200 && yes <= 400);
  return check_summary();
}
```

- [ ] **Step 3: Daftarkan tes seed dan jalankan RED**

Tambahkan `seed` ke daftar `foreach(t smoke dungeon generator ...)` di `CMakeLists.txt`, lalu:

```bash
cmake -S . -B build
cmake --build build -j8 --target test_seed
./build/test_seed
```

Expected: gagal kompilasi karena `core/Seed.hpp` belum ada.

- [ ] **Step 4: Implementasikan Vec2 dan Seed**

Di `Types.hpp` tambah `Vec2` dan deklarasi operator/`length`/`normalized`; implementasi di `Types.cpp` memakai `std::sqrt` dan mengembalikan `{0,0}` untuk vektor nol.

`Seed.cpp` memakai splitmix32:

```cpp
std::uint32_t mixSeed(std::uint32_t seed, std::uint32_t salt) {
  std::uint32_t x = seed + salt + 0x9e3779b9u;
  x = (x ^ (x >> 16)) * 0x21f0aaadu;
  x = (x ^ (x >> 15)) * 0x735a2d97u;
  return x ^ (x >> 15);
}
```

`makeFloorSeed` = `mixSeed(runSeed, 0x165667b1u + static_cast<std::uint32_t>(depth) * 0x85ebca6bu)`.
`seededRange` = `lo + static_cast<int>(mixSeed(seed, salt) % static_cast<std::uint32_t>(hi - lo + 1))`; lempar `std::invalid_argument` bila `lo > hi`.
`seededChance` = `static_cast<int>(mixSeed(seed, salt) % 100u) < percent`; `percent <= 0` false, `>= 100` true.

- [ ] **Step 5: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_seed
./build/test_smoke
```

Expected: PASS.

- [ ] **Step 6: Catat progres**

Tambahkan ke `.superpowers/progress-gui.md`:
`Ruling: Vec2 + splitmix32 seed helpers - dipakai semua sistem baru agar deterministik lintas platform - bila salah, peta/pola tidak reproducible.`

---

### Task 2: Posisi pecahan pemain dan status berbasis detik

**Files:**
- Modify: `src/core/Entity.hpp`, `src/core/Entity.cpp`
- Modify: `src/core/Player.hpp`, `src/core/Player.cpp`
- Modify: `src/core/StatusEffect.hpp`, `src/core/StatusEffect.cpp`
- Modify: `src/core/Hiccups.hpp`, `src/core/Hiccups.cpp`
- Modify: `src/core/Overconfident.hpp`, `src/core/Overconfident.cpp`
- Modify: `src/core/Scroll.hpp`, `src/core/Scroll.cpp`
- Modify: `tests/test_status_items.cpp`

**Interfaces:**
- Produces:
  - `virtual void Entity::setPos(Pos pos);`
  - `Vec2 Player::body() const;`
  - `void Player::setBody(Vec2 body);`
  - `void Player::setPos(Pos pos) override;`
  - `explicit StatusEffect(float seconds);`
  - `float StatusEffect::remaining() const;`
  - `void StatusEffect::tick(float dt);`
  - `explicit Hiccups(float seconds);`
  - `explicit Overconfident(float seconds);`
  - `static constexpr float Scroll::kHiccupSeconds = 5.0f;`

- [ ] **Step 1: Tulis tes status detik yang gagal**

Ubah `tests/test_status_items.cpp`:

```cpp
void testStatusExpires() {
  Hiccups hiccups(2.0f);
  CHECK(!hiccups.expired());
  hiccups.tick(1.0f);
  CHECK(!hiccups.expired());
  hiccups.tick(1.0f);
  CHECK(hiccups.expired());
  hiccups.tick(5.0f);
  CHECK(hiccups.expired());

  Overconfident zero(0.0f);
  CHECK(zero.expired());
}
```

Tambahkan:

```cpp
void testPlayerBodyTracksTile() {
  Player player("Tes", Pos{2, 3});
  CHECK_EQ(player.body().x, 2.5f);
  CHECK_EQ(player.body().y, 3.5f);
  player.setBody(Vec2{5.2f, 6.8f});
  CHECK_EQ(player.pos(), (Pos{5, 6}));
  player.setPos(Pos{7, 8});
  CHECK_EQ(player.body().x, 7.5f);
  CHECK_EQ(player.body().y, 8.5f);
}
```

Ganti `Hiccups(5)`/`Overconfident(5)` di tes yang ada menjadi `5.0f`, dan `Scroll` tetap. Panggil `testPlayerBodyTracksTile()`.

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_status_items
./build/test_status_items
```

Expected: gagal kompilasi karena `tick(float)`/`body()` belum ada.

- [ ] **Step 3: Implementasikan**

- `Entity::setPos` menjadi `virtual`.
- `Player` menambah `Vec2 body_`; konstruktor mengisi `{pos.x + 0.5f, pos.y + 0.5f}`.
- `Player::setBody(Vec2 b)` menyimpan `body_` lalu memanggil `Entity::setPos({static_cast<int>(std::floor(b.x)), static_cast<int>(std::floor(b.y))})`.
- `Player::setPos(Pos p)` memanggil `Entity::setPos(p)` lalu `body_ = {p.x + 0.5f, p.y + 0.5f}`.
- `StatusEffect` menyimpan `float remaining_`; `tick(float dt)` mengurangi dengan `std::max(0.0f, dt)`; `expired()` bila `remaining_ <= 0.0f`.
- `Hiccups`, `Overconfident` meneruskan `float seconds`.
- `Scroll::kHiccupSeconds = 5.0f`; `Scroll::use` memakai itu. Perbarui komentar "5 giliran" menjadi "5 detik".

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_status_items
./build/test_entities
```

Expected: PASS.

---

### Task 3: BulletField

**Files:**
- Create: `src/core/Bullet.hpp`
- Create: `src/core/BulletField.hpp`, `src/core/BulletField.cpp`
- Create: `tests/test_bullets.cpp`
- Modify: `CMakeLists.txt` (tambah `bullets` ke daftar tes core)

**Interfaces:**
- Produces:
  - `struct Bullet { Vec2 pos; Vec2 vel; };`
  - `class BulletField`:
    - `static constexpr std::size_t kMaxBullets = 300;`
    - `static constexpr float kBulletRadius = 0.12f;`
    - `bool spawn(Vec2 pos, Vec2 vel);`
    - `void advance(float dt, const Dungeon& dungeon);`
    - `std::size_t removeHits(Vec2 center, float radius);`
    - `void clear();`
    - `const std::vector<Bullet>& bullets() const;`
    - `std::size_t size() const;`

- [ ] **Step 1: Tulis tes BulletField yang gagal**

Buat `tests/test_bullets.cpp`:

```cpp
#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

#include "check.hpp"
#include "core/BulletField.hpp"
#include "core/Dungeon.hpp"
#include "core/Tile.hpp"
#include "core/Types.hpp"

using namespace rogue;

namespace {

Dungeon openMap() {
  Dungeon d(10, 10);
  for (int y = 0; y < 10; ++y)
    for (int x = 0; x < 10; ++x) d.tile({x, y}).setType(Floor);
  return d;
}

void testBulletMovesWithDt() {
  Dungeon d = openMap();
  BulletField f;
  CHECK(f.spawn(Vec2{5.5f, 5.5f}, Vec2{2.0f, 0.0f}));
  f.advance(0.5f, d);
  CHECK_EQ(f.size(), static_cast<std::size_t>(1));
  CHECK(std::fabs(f.bullets()[0].pos.x - 6.5f) < 0.0001f);
}

void testBulletPassesThroughWalls() {
  Dungeon d = openMap();
  d.tile({6, 5}).setType(Wall);
  BulletField f;
  CHECK(f.spawn(Vec2{5.5f, 5.5f}, Vec2{2.0f, 0.0f}));
  f.advance(1.0f, d);
  CHECK_EQ(f.size(), static_cast<std::size_t>(1));
  CHECK(std::fabs(f.bullets()[0].pos.x - 7.5f) < 0.0001f);
}

void testBulletDiesInSafeTile() {
  Dungeon d = openMap();
  d.tile({6, 5}).setSafe(true);
  BulletField f;
  CHECK(f.spawn(Vec2{5.5f, 5.5f}, Vec2{2.0f, 0.0f}));
  f.advance(1.0f, d);
  CHECK_EQ(f.size(), static_cast<std::size_t>(0));
}

void testBulletLeavesMap() {
  Dungeon d = openMap();
  BulletField f;
  CHECK(f.spawn(Vec2{9.5f, 5.5f}, Vec2{10.0f, 0.0f}));
  f.advance(1.0f, d);
  CHECK_EQ(f.size(), static_cast<std::size_t>(0));
}

void testRemoveHits() {
  Dungeon d = openMap();
  BulletField f;
  CHECK(f.spawn(Vec2{5.0f, 5.0f}, Vec2{0.0f, 0.0f}));
  CHECK(f.spawn(Vec2{9.0f, 9.0f}, Vec2{0.0f, 0.0f}));
  CHECK_EQ(f.removeHits(Vec2{5.0f, 5.0f}, 0.25f), static_cast<std::size_t>(1));
  CHECK_EQ(f.size(), static_cast<std::size_t>(1));
}

void testCap() {
  Dungeon d = openMap();
  BulletField f;
  for (std::size_t i = 0; i < BulletField::kMaxBullets; ++i) {
    CHECK(f.spawn(Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}));
  }
  CHECK(!f.spawn(Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}));
  CHECK_EQ(f.size(), BulletField::kMaxBullets);
}

}  // namespace

int main() {
  testBulletMovesWithDt();
  testBulletPassesThroughWalls();
  testBulletDiesInSafeTile();
  testBulletLeavesMap();
  testRemoveHits();
  testCap();
  return check_summary();
}
```

- [ ] **Step 2: Jalankan RED**

```bash
cmake -S . -B build
cmake --build build -j8 --target test_bullets
./build/test_bullets
```

Expected: gagal kompilasi karena `BulletField` belum ada.

- [ ] **Step 3: Implementasikan**

`BulletField::advance`:
- Untuk tiap bullet: `pos = pos + vel * dt`.
- Buang bila `pos.x < -2 || pos.x > width + 2 || pos.y < -2 || pos.y > height + 2`.
- Bila di dalam peta dan `dungeon.tile({floor(pos.x), floor(pos.y)}).isSafe()`, buang.
- `spawn` menolak bila `size() >= kMaxBullets`.
- `removeHits` membuang bullet dengan jarak kuadrat `< (kBulletRadius + radius)^2` dan mengembalikan jumlah yang dibuang.

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_bullets
```

Expected: PASS.

---

### Task 4: BulletPattern dan pabrik pola

**Files:**
- Create: `src/core/BulletPattern.hpp`
- Create: `src/core/BulletPatterns.cpp`
- Modify: `tests/test_bullets.cpp`

**Interfaces:**
- Produces:
  - `class BulletPattern { public: virtual ~BulletPattern() = default; virtual void update(float dt, BulletField& field, const Dungeon& dungeon) = 0; };`
  - `std::unique_ptr<BulletPattern> makeBulletPattern(std::uint32_t runSeed, int depth);`

- [ ] **Step 1: Tulis tes pola yang gagal**

Tambahkan ke `tests/test_bullets.cpp`:

```cpp
#include "core/BulletPattern.hpp"

std::vector<Bullet> runPattern(std::uint32_t seed, int depth, float seconds) {
  Dungeon d(40, 25);
  for (int y = 0; y < 25; ++y)
    for (int x = 0; x < 40; ++x) d.tile({x, y}).setType(Floor);
  BulletField f;
  auto pattern = makeBulletPattern(seed, depth);
  for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
    pattern->update(1.0f / 60.0f, f, d);
    f.advance(1.0f / 60.0f, d);
  }
  return f.bullets();
}

void testPatternDeterministic() {
  const auto a = runPattern(42u, 1, 3.0f);
  const auto b = runPattern(42u, 1, 3.0f);
  CHECK_EQ(a.size(), b.size());
  for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) {
    CHECK(std::fabs(a[i].pos.x - b[i].pos.x) < 0.0001f);
    CHECK(std::fabs(a[i].pos.y - b[i].pos.y) < 0.0001f);
  }
}

void testDifferentFloorsDiffer() {
  const auto a = runPattern(42u, 1, 3.0f);
  const auto b = runPattern(42u, 2, 3.0f);
  bool different = a.size() != b.size();
  for (std::size_t i = 0; !different && i < a.size() && i < b.size(); ++i) {
    if (std::fabs(a[i].pos.x - b[i].pos.x) > 0.01f ||
        std::fabs(a[i].pos.y - b[i].pos.y) > 0.01f) different = true;
  }
  CHECK(different);
}

void testPatternsAreDense() {
  for (int depth = 1; depth <= 4; ++depth) {
    const auto bullets = runPattern(7u, depth, 2.0f);
    CHECK(bullets.size() >= 20);
    CHECK(bullets.size() <= BulletField::kMaxBullets);
  }
}
```

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_bullets
./build/test_bullets
```

Expected: gagal kompilasi karena `makeBulletPattern` belum ada.

- [ ] **Step 3: Implementasikan pola**

`BulletPatterns.cpp` berisi empat kelas di anonymous namespace:

- `RainPattern`: `columns = 6 + mixSeed(seed, 1) % 5`; `interval = 0.55f + (mixSeed(seed, 2) % 3) * 0.1f`; `speed = 5.0f + mixSeed(seed, 3) % 3`. Tiap kolom punya `next` awal `phase + i * interval / columns`; saat `elapsed >= next`, spawn di `(x, -0.5f)` dengan `vel = {0, speed}` lalu `next += interval`.
- `SweepPattern`: `rows = 5 + mixSeed(seed, 4) % 4`; tiap baris bergantian kiri/kanan; spawn di `(-0.5f, y)` dengan `vel = {speed, 0}` atau `(width + 0.5f, y)` dengan `vel = {-speed, 0}`; `interval = 0.5f`.
- `SpiralPattern`: `centers = 1 + mixSeed(seed, 5) % 3`; posisi pusat dari seed (1/3, 1/2, 2/3 peta); tiap `0.35f` spawn `arms = 6 + mixSeed(seed, 6) % 5` bullet radial; sudut bertambah `0.4f` tiap voli; `speed = 4.5f`.
- `CrossPattern`: emitter di kisi `x = 3 + i * 6`, `y = 3 + j * 5`; tiap `0.8f` spawn 4 diagonal `(±1, ±1) * speed`; fase per emitter dari seed; `speed = 4.0f`.

`makeBulletPattern(runSeed, depth)`:
```cpp
const std::uint32_t family = (mixSeed(runSeed, 0xB17E7u) + static_cast<std::uint32_t>(depth)) % 4u;
const std::uint32_t seed = makeFloorSeed(runSeed, depth);
switch (family) { case 0: return std::make_unique<RainPattern>(seed); ... }
```

Semua pola memakai `dungeon.width()/height()` saat update, bukan ukuran tetap.

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_bullets
```

Expected: PASS. Bila pola belum cukup padat, naikkan jumlah emitter/voli sampai tes `>= 20` lulus, tanpa mengubah ambang tes.

---

### Task 5: Safe room dari seed di DungeonGenerator

**Files:**
- Modify: `src/core/DungeonGenerator.hpp`, `src/core/DungeonGenerator.cpp`
- Modify: `tests/test_generator.cpp`

**Interfaces:**
- Produces: `Dungeon DungeonGenerator::generate(int w, int h, Rng& rng, std::uint32_t floorSeed) const;`

- [ ] **Step 1: Ubah tes generator menjadi RED**

Ganti semua panggilan `generator.generate(w, h, rng)` menjadi `generator.generate(w, h, rng, seed)`.

Tambahkan:

```cpp
void testLootRoomFollowsSeed() {
  const DungeonGenerator generator;
  for (unsigned seed = 1; seed <= 200; ++seed) {
    Rng r1(seed);
    Rng r2(seed);
    Dungeon a = generator.generate(40, 25, r1, seed);
    Dungeon b = generator.generate(40, 25, r2, seed);
    CHECK_EQ(a.lootCenter().has_value(), b.lootCenter().has_value());
    if (a.lootCenter().has_value()) CHECK_EQ(*a.lootCenter(), *b.lootCenter());
  }
}
```

Ganti tes hash tata letak tetap (konstanta `416377646928606435ULL`) dengan determinisme:

```cpp
std::uint64_t layoutHash(unsigned seed) {
  Rng rng(seed);
  Dungeon d = DungeonGenerator{}.generate(40, 25, rng, seed);
  std::uint64_t h = 1469598103934665603ULL;
  for (int y = 0; y < 25; ++y)
    for (int x = 0; x < 40; ++x) {
      h ^= static_cast<std::uint64_t>(d.tile({x, y}).type()) + 1;
      h *= 1099511628211ULL;
    }
  return h;
}
// di main:
for (unsigned seed = 1; seed <= 50; ++seed) {
  CHECK_EQ(layoutHash(seed), layoutHash(seed));
}
```

Alasan perubahan: urutan draw RNG berubah karena safe room tidak lagi memakai RNG; konstanta lama tidak berlaku.

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_generator
./build/test_generator
```

Expected: gagal kompilasi karena signature lama.

- [ ] **Step 3: Implementasikan**

- Signature baru `generate(w, h, rng, floorSeed)`.
- Ganti `randomBetween(rng, 1, 100) <= kLootRoomChance` dengan `seededChance(floorSeed, 0x1001u, kLootRoomChance)`.
- Ganti `randomBetween(rng, 1, rooms.size()-2)` dengan `seededRange(floorSeed, 0x1002u, 1, rooms.size()-2)`.
- Sisa layout tetap memakai `rng`.

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_generator
```

Expected: PASS.

---

### Task 6: GameController real-time, gerak bebas, tanpa musuh

**Files:**
- Modify: `src/controller/GameController.hpp`, `src/controller/GameController.cpp`
- Rewrite: `tests/test_controller.cpp` (bagian GameController)

**Interfaces:**
- Produces:
  - `void GameController::update(float dt, Vec2 move);`
  - `Vec2 GameController::playerBody() const;`
  - `bool GameController::isInvulnerable() const;` (dipakai Task 8, deklarasikan sekarang)
- Removes: `movePlayer(Dir)`, `attackEnemy`, `runEnemyPhase`, `placeEnemies`, `endTurn`.
- Constants: `kPlayerRadius = 0.32f`, `kPlayerSpeed = 4.5f`, `kMaxDt = 0.1f`.

- [ ] **Step 1: Tulis tes gerak yang gagal**

Pertahankan tes `InputValidator` dan `FortuneTeller`. Ganti tes GameController lama dengan tes berikut (hapus tes musuh/combat/turn-based yang tidak relevan; alasan: musuh tidak lagi di-spawn dan `movePlayer` diganti `update`).

```cpp
void testUpdateBeforeStartThrows() {
  GameController c;
  CHECK_THROWS(c.update(0.016f, Vec2{1.0f, 0.0f}), InvalidMoveException);
  CHECK_THROWS(c.useItem(0), InvalidMoveException);
}

void testInitialFloorHasNoEnemies() {
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    CHECK_EQ(countEnemies(c.dungeon()), 0);
    CHECK_EQ(c.playerPos(), c.dungeon().start());
    CHECK_EQ(c.playerBody().x, c.dungeon().start().x + 0.5f);
    CHECK_EQ(manhattan(petRockPos(c.dungeon()), c.dungeon().start()), 1);
  }
}

void testContinuousMovement() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  const Vec2 before = c.playerBody();
  c.update(0.1f, Vec2{1.0f, 0.0f});
  CHECK(c.playerBody().x > before.x);
  CHECK_EQ(c.playerBody().y, before.y);
  CHECK_EQ(c.summary().steps, 0);  // belum melewati batas petak
  c.update(0.5f, Vec2{1.0f, 0.0f});  // dt dibatasi 0,1
  CHECK(c.playerBody().x > before.x);
  CHECK_EQ(c.playerBody().y, before.y);
}

void testDiagonalIsNormalized() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  const Vec2 before = c.playerBody();
  c.update(0.1f, Vec2{1.0f, 1.0f});
  const float dx = c.playerBody().x - before.x;
  const float dy = c.playerBody().y - before.y;
  CHECK(std::fabs(dx - dy) < 0.0001f);
  CHECK(std::fabs(std::sqrt(dx * dx + dy * dy) - 0.45f) < 0.02f);
}

void testNeverEntersWall() {
  GameController c;
  c.startRun("Budi", "8", Difficulty::Mudah);
  const Vec2 dirs[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}};
  for (int i = 0; i < 200; ++i) {
    c.update(0.1f, dirs[i % 6]);
    const Vec2 b = c.playerBody();
    const int tx = static_cast<int>(std::floor(b.x));
    const int ty = static_cast<int>(std::floor(b.y));
    CHECK(c.dungeon().inBounds({tx, ty}));
    CHECK(c.dungeon().tile({tx, ty}).isWalkable());
  }
}
```

- [ ] **Step 2: Tulis tes WallBump/Moved yang gagal**

```cpp
void testWallBumpOncePerContact() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "5", Difficulty::Mudah);
  Dungeon& d = mutableDungeon(c);
  Pos spot;
  CHECK(findWallOnLeft(d, spot));
  playerOf(c).setPos(spot);
  recorder.events.clear();
  for (int i = 0; i < 20; ++i) c.update(0.05f, Vec2{-1.0f, 0.0f});
  CHECK_EQ(recorder.count(EventType::WallBump), 1);
  for (int i = 0; i < 5; ++i) c.update(0.05f, Vec2{1.0f, 0.0f});
  for (int i = 0; i < 5; ++i) c.update(0.05f, Vec2{-1.0f, 0.0f});
  CHECK_EQ(recorder.count(EventType::WallBump), 2);
}
```

`findWallOnLeft` tetap dipakai dari tes lama.

- [ ] **Step 3: Jalankan RED**

```bash
cmake --build build -j8 --target test_controller
./build/test_controller
```

Expected: gagal kompilasi karena `update`/`playerBody` belum ada dan `movePlayer` masih dipakai tes lain.

- [ ] **Step 4: Implementasikan update dan collision**

- Tambah `Vec2 body_` di `Player` (Task 2).
- `GameController::update(float dt, Vec2 move)`:
  - `requireRunning();`
  - `dt = std::clamp(dt, 0.0f, kMaxDt);`
  - `Vec2 dir = normalized(move);`
  - `moveBody(dir, dt);`
  - `openChestsOnContact();`
  - `descendIfOnStairs();`
  - (bullet/status ditambahkan Task 8/9)
- `moveBody`:
  - `const Vec2 delta = dir * (kPlayerSpeed * dt);`
  - Coba sumbu x, lalu y. Untuk tiap sumbu, `circleHitsWall` memeriksa semua tile yang beririsan dengan kotak `[x-r, x+r] x [y-r, y+r]`; `Wall`/di luar peta dianggap menabrak.
  - Bila salah satu sumbu tertahan, set `touchingWall_`; bila belum `touchingWall_`, emit `WallBump` dan push log lama.
  - Bila tidak tertahan, `touchingWall_ = false`.
  - Bila tile bulat berubah, `++steps_`, emit `Moved`.
- Hapus `placeEnemies`, `makeEnemy`, `attackEnemy`, `runEnemyPhase`, `endTurn`, `tickStatuses`; hapus include Enemy/Goblin/Slime/Ghost.
- `buildFloor` tetap memanggil `placePetRock` dan `placeChests`; Pet Rock tidak pernah `act`.
- `useItem` tidak lagi memanggil `endTurn`.
- `GameScreen` masih memakai `movePlayer` sampai Task 12; sementara tambahkan adaptor `movePlayer`? **Jangan.** Ubah `GameScreen` minimal di task ini agar tetap kompilasi: ganti panggilan `movePlayer` dengan `update(0.0f, ...)` dan hapus mapping WASD/panah. Detail lengkap di Task 12.

- [ ] **Step 5: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_controller
```

Expected: PASS untuk tes baru. Tes lama yang dihapus tidak lagi ada.

---

### Task 7: Lantai, safe room, dan peti dari seed

**Files:**
- Modify: `src/controller/GameController.hpp`, `src/controller/GameController.cpp`
- Modify: `tests/test_controller.cpp`

**Interfaces:**
- Produces:
  - `std::uint32_t GameController::runSeed() const;` (untuk tes determinisme)
  - `std::uint32_t GameController::floorSeed() const;`

- [ ] **Step 1: Tulis tes seed lantai yang gagal**

```cpp
void testFloorSeedDeterministic() {
  GameController a;
  GameController b;
  a.startRun("Budi", "123", Difficulty::Normal);
  b.startRun("Budi", "123", Difficulty::Normal);
  CHECK_EQ(a.runSeed(), 123u);
  CHECK_EQ(a.floorSeed(), b.floorSeed());
  CHECK_EQ(a.dungeon().start(), b.dungeon().start());
  CHECK_EQ(a.dungeon().stairs(), b.dungeon().stairs());
  CHECK_EQ(a.dungeon().lootCenter().has_value(), b.dungeon().lootCenter().has_value());
}

void testChestCountFollowsSeed() {
  for (unsigned seed = 1; seed <= 100; ++seed) {
    GameController a;
    GameController b;
    a.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    b.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    CHECK_EQ(chestsOf(mutableDungeon(a)).size(), chestsOf(mutableDungeon(b)).size());
  }
  std::set<std::size_t> counts;
  int withLoot = 0;
  int withoutLoot = 0;
  for (unsigned seed = 1; seed <= 300; ++seed) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    const auto chests = chestsOf(mutableDungeon(c));
    if (!c.dungeon().lootCenter().has_value()) {
      ++withoutLoot;
      CHECK(chests.empty());
      continue;
    }
    ++withLoot;
    CHECK(chests.size() >= 1 && chests.size() <= 3);
    counts.insert(chests.size());
  }
  CHECK(withLoot > 0);
  CHECK(withoutLoot > 0);
  CHECK_EQ(counts.size(), static_cast<std::size_t>(3));
}
```

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_controller
./build/test_controller
```

Expected: gagal karena `runSeed`/`floorSeed` belum ada dan peti masih memakai RNG global.

- [ ] **Step 3: Implementasikan**

- `startRun`: simpan `runSeed_ = seed.value_or(random_device)`; `rng_.seed(runSeed_)`.
- `buildFloor`:
  - `floorSeed_ = makeFloorSeed(runSeed_, hero->depth());`
  - `Rng floorRng(floorSeed_);`
  - `dungeon_ = generator_.generate(kMapWidth, kMapHeight, floorRng, floorSeed_);`
- `placeChests`:
  - `const int wanted = seededRange(floorSeed_, 0x2001u, 1, kMaxChestsPerRoom);`
  - Posisi: `Rng pick(mixSeed(floorSeed_, 0x2002u));` lalu `randomBetween(pick, ...)`.
  - Isi: `if (seededChance(floorSeed_, 0x2003u + i, kChestScrollChance))`.
- `descend` memanggil `buildFloor` yang menghitung `floorSeed_` baru.
- Query `runSeed()`/`floorSeed()`.

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_controller
```

Expected: PASS.

---

### Task 8: Bullet di controller, damage, i-frame, kematian

**Files:**
- Modify: `src/controller/GameController.hpp`, `src/controller/GameController.cpp`
- Modify: `tests/test_controller.cpp`

**Interfaces:**
- Produces:
  - `const std::vector<Bullet>& GameController::bullets() const;`
  - `bool GameController::isInvulnerable() const;`
- Constants: `kInvulnerableSeconds = 1.0f`, `kPlayerHitRadius = 0.25f`.

- [ ] **Step 1: Tulis tes bullet yang gagal**

```cpp
void testBulletsAppearAndMove() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  for (int i = 0; i < 120; ++i) c.update(1.0f / 60.0f, Vec2{});
  CHECK(!c.bullets().empty());
  const Vec2 before = c.bullets()[0].pos;
  c.update(0.1f, Vec2{});
  CHECK(c.bullets()[0].pos.x != before.x || c.bullets()[0].pos.y != before.y);
}

void testBulletDamageAndInvulnerability() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  // Pemain berdiri di petak aman buatan agar bullet tidak hilang karena safe.
  Dungeon& d = mutableDungeon(c);
  const Pos p = c.playerPos();
  d.tile(p).setSafe(false);
  // Kosongkan bullet pola, lalu tembak manual lewat update tidak memungkinkan;
  // gunakan bullet yang ada dan paksa posisinya? Tidak ada API injeksi.
  // Sebagai gantinya, uji lewat BulletField (Task 3) + controller dengan
  // memanggil update sampai pemain terkena, lalu cek hp/i-frame.
  int hpBefore = c.playerHp();
  bool hit = false;
  for (int i = 0; i < 3000 && !c.isOver(); ++i) {
    c.update(1.0f / 60.0f, Vec2{});
    if (c.playerHp() < hpBefore) { hit = true; break; }
  }
  CHECK(hit);
  CHECK(c.isInvulnerable());
  const int hpAfter = c.playerHp();
  c.update(0.5f, Vec2{});
  CHECK_EQ(c.playerHp(), hpAfter);  // masih kebal
  c.update(0.6f, Vec2{});
  CHECK(!c.isInvulnerable());
}
```

Tes di atas bergantung pada pola mengenai pemain saat diam; bisa lama. Lebih baik tambahkan API uji yang sah: `void spawnBulletForTest(Vec2 pos, Vec2 vel);`? Jangan. Gunakan `BulletField` langsung untuk collision, dan uji integrasi dengan menggerakkan pemain ke jalur bullet yang diketahui. Alternatif yang deterministik: expose `void addBullet(Vec2 pos, Vec2 vel);` sebagai API publik? Itu bukan fitur game.

**Keputusan plan:** tambahkan method publik `void spawnBullet(Vec2 pos, Vec2 vel);` ke `GameController` yang meneruskan ke `bullets_.spawn`. Ini berguna untuk tes dan tidak mengandung logika bisnis. Tes menggunakannya untuk menaruh bullet tepat di pemain.

```cpp
void testBulletDamageAndInvulnerability() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  CHECK_EQ(c.playerHp(), Player::kMaxHp - 1);
  CHECK(c.isInvulnerable());

  const int hp = c.playerHp();
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(0.5f, Vec2{});
  CHECK_EQ(c.playerHp(), hp);  // kebal, bullet lewat

  c.update(0.6f, Vec2{});
  CHECK(!c.isInvulnerable());
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  CHECK_EQ(c.playerHp(), hp - 1);
}

void testBulletDiesInSafeRoomWithoutDamage() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  Dungeon& d = mutableDungeon(c);
  const Pos p = c.playerPos();
  d.tile(p).setType(Floor);
  d.tile(p).setSafe(true);
  const int hp = c.playerHp();
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  CHECK_EQ(c.playerHp(), hp);
  CHECK(c.bullets().empty());
}

void testDeathByBullet() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "5", Difficulty::Mudah);
  playerOf(c).takeDamage(Player::kMaxHp - 1);
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  CHECK(c.isOver());
  CHECK_EQ(recorder.count(EventType::PlayerDied), 1);
  CHECK_EQ(recorder.events.back().detail, std::string("Peluru"));
  CHECK_THROWS(c.update(0.016f, Vec2{}), InvalidMoveException);
}
```

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_controller
./build/test_controller
```

Expected: gagal karena `spawnBullet`/`bullets`/`isInvulnerable` belum ada.

- [ ] **Step 3: Implementasikan**

- `buildFloor` membuat `bullets_.clear(); pattern_ = makeBulletPattern(runSeed_, depth); invulnerable_ = 1.0f;`.
- `update` setelah gerak:
  - `pattern_->update(dt, bullets_, *dungeon_);`
  - `bullets_.advance(dt, *dungeon_);`
  - Bila `invulnerable_ <= 0`: `const std::size_t hits = bullets_.removeHits(playerBody(), kPlayerHitRadius);` bila `hits > 0`, damage 1, `invulnerable_ = 1.0f`, emit `Attacked` detail "Peluru" value 1, log "Kamu tertembak peluru (-1 HP).", cek mati.
  - `invulnerable_ = std::max(0.0f, invulnerable_ - dt);`
- Mati: `over_ = true`, log "Kamu tewas tertembak peluru. Setidaknya kamu jadi cerita lucu.", emit `PlayerDied` detail "Peluru".
- `spawnBullet` meneruskan ke `bullets_.spawn`.
- Saat `over_`, `update` melempar `InvalidMoveException` lewat `requireRunning`.

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_controller
```

Expected: PASS.

---

### Task 9: Status real-time di controller

**Files:**
- Modify: `src/controller/GameController.hpp`, `src/controller/GameController.cpp`
- Modify: `tests/test_controller.cpp`

**Interfaces:**
- Produces: `void GameController::applyStatuses(float dt, Vec2& move);` (private)
- Constant: `kStatusInterval = 0.25f`.

- [ ] **Step 1: Tulis tes status real-time yang gagal**

```cpp
void testStatusExpiresWithTime() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  playerOf(c).addStatus(std::make_unique<Hiccups>(0.5f));
  CHECK_EQ(c.statusNames().size(), static_cast<std::size_t>(1));
  c.update(0.3f, Vec2{});
  CHECK_EQ(c.statusNames().size(), static_cast<std::size_t>(1));
  c.update(0.3f, Vec2{});
  CHECK(c.statusNames().empty());
}

void testHiccupsCanChangeDirection() {
  bool changed = false;
  for (std::uint32_t seed = 1; seed <= 20 && !changed; ++seed) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Mudah);
    playerOf(c).addStatus(std::make_unique<Hiccups>(5.0f));
    const Vec2 before = c.playerBody();
    c.update(0.1f, Vec2{1.0f, 0.0f});
    if (std::fabs(c.playerBody().y - before.y) > 0.01f) changed = true;
  }
  CHECK(changed);
}
```

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_controller
./build/test_controller
```

Expected: gagal karena status belum di-tick oleh `update`.

- [ ] **Step 3: Implementasikan**

- `applyStatuses(dt, move)`:
  - `statusClock_ += dt;`
  - Bila `statusClock_ >= kStatusInterval`: hitung `Dir dominant` dari `move` (sumbu dominan), panggil `modifyMove` berurutan pada semua status, simpan `statusDir_`, reset `statusClock_ = 0`.
  - Bila `statusDir_ != dominant` dan `statusDir_ != Dir::None`, ganti `move` menjadi vektor kartinal `statusDir_`.
  - Bila `statusDir_ == Dir::None`, `move = {0,0}`.
  - Tick semua status dengan `dt`; buang yang `expired()`.
- Panggil `applyStatuses` sebelum `moveBody`.
- Saat run baru, `statusClock_ = 0`, `statusDir_ = Dir::None`.
- Hapus pemanggilan `onTurnStart` (atau biarkan no-op).

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_controller
./build/test_status_items
```

Expected: PASS.

---

### Task 10: InputFrame dan RaylibInput

**Files:**
- Modify: `src/ui/InputFrame.hpp`
- Modify: `src/platform/RaylibInput.cpp`

**Interfaces:**
- Produces in `InputFrame`:
  - `float dt = 0.0f;`
  - `float moveX = 0.0f;`
  - `float moveY = 0.0f;`

- [ ] **Step 1: Tambah field dan isi dari raylib**

`InputFrame.hpp`:
```cpp
struct InputFrame {
  std::vector<Key> pressed;
  std::string typed;
  bool clicked = false;
  int mouseX = 0;
  int mouseY = 0;
  float dt = 0.0f;
  float moveX = 0.0f;
  float moveY = 0.0f;
  ...
};
```

`RaylibInput.cpp`:
```cpp
frame.dt = GetFrameTime();
const bool up = IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
const bool down = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN);
const bool left = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
const bool right = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);
frame.moveX = static_cast<float>((right ? 1 : 0) - (left ? 1 : 0));
frame.moveY = static_cast<float>((down ? 1 : 0) - (up ? 1 : 0));
```

- [ ] **Step 2: Build**

```bash
cmake --build build -j8
```

Expected: kompilasi sukses. Tidak ada tes unit baru; `test_platform` tetap ada dan hanya berjalan dengan display.

---

### Task 11: Viewport tanpa pemain, origin, legenda bullet

**Files:**
- Modify: `src/ui/Viewport.hpp`, `src/ui/Viewport.cpp`
- Modify: `tests/test_viewport.cpp`

**Interfaces:**
- Produces: `Pos viewportOrigin(const GameController& controller, int viewW, int viewH);`
- Changes: `buildViewport` tidak memasukkan pemain; `legend()` memakai `* Peluru`.

- [ ] **Step 1: Ubah tes viewport menjadi RED**

- `testPlayerIsAlwaysInViewport` diganti `testOriginCentersAndClamps`:

```cpp
void testOriginCentersAndClamps() {
  GameController c;
  c.startRun("Budi", "1", Difficulty::Normal);
  Player& p = playerOf(c);
  struct Case { Pos pos; Pos expected; };
  const Case cases[] = {
      {Pos{20, 12}, Pos{12, 7}},
      {Pos{1, 1}, Pos{0, 0}},
      {Pos{38, 23}, Pos{23, 13}},
  };
  for (const Case& t : cases) {
    p.setPos(t.pos);
    CHECK_EQ(viewportOrigin(c, kViewW, kViewH), t.expected);
  }
}
```

- `testEntityGlyphsAndColors`: hapus cek `@`; pemain tidak ada di grid.
- `testDeadEntitiesAreNotDrawnAndPlayerIsOnTop` diganti `testDeadEntitiesAreNotDrawn`; hapus cek `@`.
- `testViewportLargerThanMapIsPadded`: hapus cek `findGlyph(grid, '@')`.
- `testLegend`: ganti tiga musuh dengan `* Peluru`; `enemies` menjadi 1 (bullet) atau ubah nama hitungan menjadi hazard. Pakai:

```cpp
CHECK(has('*', ColorId::Red, "Peluru"));
CHECK_EQ(enemies, 1);
```

- `testTilesAreDrawnWithGlyphsAndColors`: hapus `if (world == p) continue;` karena pemain tidak menimpa petak.

Alasan perubahan: pemain digambar terpisah oleh `GameScreen` agar gerak halus; legenda mengikuti isi dungeon baru.

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_viewport
./build/test_viewport
```

Expected: gagal kompilasi karena `viewportOrigin` belum ada.

- [ ] **Step 3: Implementasikan**

- Pindahkan logika `clampedOrigin` ke `viewportOrigin`; validasi `viewW/H > 0`, panggil `controller.dungeon()` dan `controller.playerPos()`.
- `buildViewport` memanggil `viewportOrigin`.
- Hapus loop yang menggambar pemain; tetap gambar entity statis (Goblin/Slime/Ghost bila ditambahkan manual, PetRock, Chest).
- `legend()`: `@ Kamu`, `* Peluru` (Red, `enemy=true`), `o Batu`, `C Peti`, `> Tangga`, `  Zona aman`, `# Tembok`.

- [ ] **Step 4: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_viewport
```

Expected: PASS.

---

### Task 12: GameScreen input real-time, gambar pemain dan bullet

**Files:**
- Create: `src/ui/BulletSprite.hpp`, `src/ui/BulletSprite.cpp`
- Modify: `src/ui/GameScreen.cpp`
- Modify: `src/ui/GameScreen.hpp` (bila perlu deklarasi helper)
- Modify: `CMakeLists.txt` (tambah `BulletSprite.cpp` ke `rogue_ui`)
- Modify: `tests/test_gamescreen.cpp`
- Create: `tests/test_bulletsprite.cpp` atau tambahkan ke `test_canvas.cpp`

**Interfaces:**
- Produces:
  - `void drawBulletSprite(ICanvas& canvas, int centerX, int centerY, Rgb outline, Rgb fill);`
  - `GameScreen::update` memanggil `controller.update(input.dt, Vec2{input.moveX, input.moveY})`; hanya karakter `1`-`9` yang memakai item.

- [ ] **Step 1: Tulis tes sprite bullet yang gagal**

Tambahkan ke `tests/test_canvas.cpp`:

```cpp
void testBulletSpriteKeepsWallBackground() {
  RecordingCanvas canvas;
  const Rgb wall = colorOf(ColorId::Dim);
  canvas.fillRect(100, 100, 32, 32, wall);
  drawBulletSprite(canvas, 116, 116, colorOf(ColorId::Default), colorOf(ColorId::Red));
  CHECK_EQ(canvas.rects(wall).size(), static_cast<std::size_t>(1));
  const auto red = canvas.rects(colorOf(ColorId::Red));
  CHECK_EQ(red.size(), static_cast<std::size_t>(1));
  CHECK(red[0].x > 100 && red[0].x + red[0].w < 132);
  CHECK(red[0].y > 100 && red[0].y + red[0].h < 132);
}
```

- [ ] **Step 2: Jalankan RED**

```bash
cmake --build build -j8 --target test_canvas
./build/test_canvas
```

Expected: gagal kompilasi karena `drawBulletSprite` belum ada.

- [ ] **Step 3: Implementasikan sprite**

`BulletSprite.cpp`:
```cpp
void drawBulletSprite(ICanvas& canvas, int cx, int cy, Rgb outline, Rgb fill) {
  canvas.fillRect(cx - 5, cy - 5, 10, 10, outline);
  canvas.fillRect(cx - 3, cy - 3, 6, 6, fill);
}
```

- [ ] **Step 4: Ubah tes GameScreen menjadi RED**

- `InputFrame typed(...)` tetap; tambah helper `held(float x, float y, float dt)`.
- `testPlayerGlyphIsCenteredInTile` menghitung posisi dari `controller.playerBody()` dan `viewportOrigin`, lalu mencari `@` di teks (bukan grid).
- `testLegend` mencari "Peluru", bukan "Goblin".
- `testInputMapsToController`: ganti tes WASD/panah menjadi:

```cpp
InputFrame f;
f.dt = 0.1f;
f.moveX = 1.0f;
const Vec2 before = fx.controller.playerBody();
screen.update(f);
CHECK(fx.controller.playerBody().x > before.x);
```

Item tetap lewat `typed("9")`/`typed("1")`.
- `testGameOverIsScheduledOnce`: sisa 1 HP, `fx.controller.spawnBullet(fx.controller.playerBody(), Vec2{});`, lalu `screen.update(held(0, 0, 0.016f));`.
- `testHudShowsFullInventory`: `Hiccups(5.0f)`.
- `testWorstCaseLayoutFits`: pakai `held(1, 0, 0.1f)` berulang.

- [ ] **Step 5: Jalankan RED GameScreen**

```bash
cmake --build build -j8 --target test_gamescreen
./build/test_gamescreen
```

Expected: gagal karena `GameScreen` masih memakai `movePlayer`.

- [ ] **Step 6: Implementasikan GameScreen**

- `update`:
  - Bila `finished_`, return.
  - `context_.controller.update(input.dt, Vec2{input.moveX, input.moveY});` dalam try/catch.
  - Proses `input.typed` hanya untuk `'1'`-`'9'`; panggil `useItem`.
  - Bila `isOver()`, `finished_ = true; screens.go(GameOver);`.
- `drawMap`: tetap memakai `buildViewport` (tanpa pemain).
- `drawBullets`:
  - `const Pos origin = viewportOrigin(controller, kViewW, kViewH);`
  - Untuk tiap bullet, hitung `cx = kMapX + (bullet.pos.x - origin.x) * kTile`, `cy` serupa; lewati bila di luar panel; `drawBulletSprite(canvas, cx, cy, ink(), colorOf(ColorId::Red));`.
- `drawPlayer`: posisi dari `playerBody()`; warna `Yellow` bila `isInvulnerable()`, selain itu `Cyan`; gambar `@` berukuran `kGlyphSize` di tengah tile.
- Footer: `"WASD/Panah ditahan: gerak | 1-9: pakai item | Esc: keluar"`.
- `draw` urutan: background, map, bullets, player, HUD, log, legend, footer.

- [ ] **Step 7: Jalankan GREEN**

```bash
cmake --build build -j8
./build/test_canvas
./build/test_gamescreen
```

Expected: PASS, termasuk `allInside(960, 680)` dengan `charWidth = 16`.

---

### Task 13: main.cpp tanpa achievement mustahil

**Files:**
- Modify: `src/main.cpp`

- [ ] **Step 1: Ubah registrasi**

Hapus include dan `achievements.push_back` untuk `SlimeVictim` dan `Pacifist`; sisakan `WallBumper`.

- [ ] **Step 2: Build**

```bash
cmake --build build -j8
```

Expected: sukses.

---

### Task 14: Verifikasi penuh dan ledger

**Files:**
- Create/Modify: `.superpowers/progress-gui.md`

- [ ] **Step 1: Catat rulings**

Tulis di `.superpowers/progress-gui.md`:

```markdown
# Progress GUI

Ruling: Gerak pemain bebas piksel - dipilih pengguna - bila salah, collision dan tes harus dirombak.
Ruling: Emitter bullet seluruh lantai - dipilih pengguna - bila salah, pola dan kepadatan berubah total.
Ruling: Durasi status dalam detik - dipilih pengguna - menggantikan keputusan lama 5 giliran.
Ruling: 1 HP + kebal 1 detik - dipilih pengguna - bila salah, keseimbangan berubah.
Ruling: Safe room/peti deterministik tetapi bervariasi - dipilih pengguna - bila salah, seed tidak reproducible.
Ruling: README tidak disentuh - diminta pengguna - README masih menyebut proyek UAS.
Ruling: BulletField terpisah dari Entity - bullet tidak menempati petak - bila salah, Dungeon harus menampung posisi pecahan.
Ruling: RNG per lantai - agar lantai tidak bergeser karena pemakaian RNG sebelumnya - bila salah, seed tidak stabil antar-lantai.
Ruling: Pet Rock hiasan diam - fase musuh hilang - bila salah, Pet Rock perlu AI real-time.
Ruling: Hanya WallBumper terdaftar - SlimeVictim/Pacifist mustahil - bila salah, achievement kosong.
Ruling: Peti terbuka otomatis - gerak bebas tidak punya tombol interaksi - bila salah, perlu tombol E.
Ruling: Kamera snap per petak - menghindari refactor render - bila salah, kamera terasa kurang halus.
```

- [ ] **Step 2: Build dan tes GCC**

```bash
cmake -S . -B build
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

Expected: 100% lulus, tanpa warning dari kode kita.

- [ ] **Step 3: Build dan tes Clang**

```bash
CXX=clang++ cmake -S . -B /tmp/build_clang
cmake --build /tmp/build_clang -j8
ctest --test-dir /tmp/build_clang --output-on-failure
```

Expected: 100% lulus.

- [ ] **Step 4: Cek tampilan nyata**

```bash
timeout 8 xvfb-run -a ./build/generic_roguelike_game
```

Expected: proses berjalan tanpa crash sampai timeout (kode 124). Bila ingin keluar rapi, pakai `xdotool key Escape` setelah jendela muncul.

- [ ] **Step 5: Ringkas**

Tulis ringkasan 1-3 kalimat: apa yang berubah, hasil ctest, dan apa yang belum teruji. Sertakan "Rulings I made" dan "Deferred minors".

---

## Catatan Eksekusi

- Kerjakan berurutan; Task 6 bergantung pada Task 1-5, Task 8 pada Task 3-4, Task 12 pada Task 6-11.
- Setelah setiap task, jalankan tes target dan pastikan RED terlihat sebelum GREEN.
- Jangan mengubah README.
- Jangan menjalankan `git init` atau commit.
