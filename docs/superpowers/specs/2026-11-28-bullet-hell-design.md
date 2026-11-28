# Bullet Hell Roguelike Design

Tanggal: 2026-11-28
Status: disetujui pengguna (README dikecualikan)

## Intent

Mengubah `generic_roguelike_game` dari roguelike berbasis giliran dengan musuh
di dungeon menjadi roguelike bullet hell real-time di peta petak. Peta, ruang
loot, peti, item, status, seed, skor, dan UI raylib tetap dipakai. README
sengaja tidak diubah atas permintaan pengguna.

## Goals

- Pemain bergerak bebas per piksel dengan tombol ditahan (WASD/panah).
- Bullet dipancarkan dari emitter yang tersebar di seluruh lantai, dengan pola
  berbeda tiap lantai, banyak, dan mudah diprediksi.
- Bullet menembus tembok, hilang saat mengenai pemain (1 HP + kebal 1 detik)
  dan saat memasuki petak safe room (tanpa damage).
- Bullet yang berada di petak tembok terlihat jelas di atas latar warna tembok.
- Safe room dan jumlah peti deterministik dari seed lantai, tetapi tetap
  bervariasi antar-seed.
- Musuh Goblin/Slime/Hantu tidak lagi muncul di dungeon.
- Durasi status memakai detik, bukan giliran.

## Non-goals

- Menulis ulang README (dibatalkan pengguna).
- Menghapus kelas musuh lama atau tesnya.
- Menambah achievement baru.
- Kamera piksel-halus: kamera tetap snap per petak; pemain dan bullet bergerak
  halus di dalam viewport.
- Multiplayer, jaringan, atau penyimpanan progres.

## Constraints

- `core/` dan `controller/` tidak boleh meng-include raylib/miniaudio dan tidak
  memakai `rand()`/`srand()`.
- `src/ui` tidak boleh meng-include raylib.
- Teks layar ASCII dan muat di 960x680, termasuk `RecordingCanvas::charWidth = 16`.
- Tes tidak boleh butuh display; `test_platform` tetap SKIP tanpa display.
- Tidak menambah dependensi. Folder bukan repo git: jangan `git init`.
- Jangan menghapus file tanpa izin.
- TDD: tes RED dulu, lalu implementasi GREEN.

## Keputusan Pengguna

1. Gerak pemain bebas piksel dengan tombol ditahan.
2. Emitter bullet tersebar di seluruh lantai.
3. Durasi status dalam detik (menggantikan keputusan lama "5 giliran").
4. 1 bullet = 1 HP, kebal 1 detik; bullet yang lewat saat kebal tidak hilang.
5. Safe room dan jumlah peti deterministik dari seed, tetapi bervariasi.
6. README tidak disentuh.

## Keputusan Desain (boleh dikoreksi)

- Bullet disimpan di `BulletField` terpisah, bukan `Entity`, karena tidak
  menempati petak dan menembus tembok.
- `Player` menyimpan `Vec2 body_` (satuan petak); `Entity::pos()` tetap `Pos`
  bulat agar `entityAt`, peti, dan tangga lama tetap bekerja.
- Setiap lantai memakai RNG sendiri dari `floorSeed`, sehingga lantai yang sama
  tidak terpengaruh urutan pemakaian RNG lantai sebelumnya.
- Pola: Hujan, Sapuan, Pusaran, Silang. Keluarga pola bergilir per lantai
  (`(mixSeed(runSeed, salt) + depth) % 4`); fase, jumlah emitter, jarak, dan
  kecepatan dari `floorSeed`.
- Peti terbuka otomatis saat disentuh; bila tas penuh, pesan dicatat sekali per
  kontak.
- Tangga turun otomatis saat petaknya diinjak. Tidak ada kebal khusus saat
  masuk lantai baru; pemain langsung harus menghindar.
- Pet Rock tetap muncul sebagai hiasan diam (tidak mengejar/menghalangi).
- Hanya `WallBumper` yang didaftarkan; `SlimeVictim` dan `Pacifist` tidak
  mungkin lagi tetapi kelas dan tesnya dipertahankan.
- Skor tetap `(depth - 1) * 100 + steps`; `RunSummary::kills` dipertahankan
  tetapi selalu 0.
- Kamera memakai petak pemain yang dibulatkan (`viewportOrigin`), bukan posisi
  pecahan.

## Gameplay Loop

1. Pemain mulai di ruang awal lantai 1.
2. Emitter di seluruh lantai memancarkan bullet sesuai pola lantai.
3. Pemain bergerak bebas menghindari bullet, mengambil peti di safe room, lalu
   menginjak tangga.
4. Setiap lantai baru memakai seed turunan, pola bullet baru, dan susunan safe
   room/peti yang deterministik.
5. HP 0 karena bullet mengakhiri run; skor disimpan seperti sebelumnya.

## Arsitektur

### Core baru

- `core/Types.hpp`: `Vec2 { float x, y; }`, operator `+`, `-`, `*`, `length`,
  `normalized`.
- `core/Seed.hpp/cpp`: `mixSeed`, `makeFloorSeed`, `seededRange`, `seededChance`.
- `core/Bullet.hpp`: `struct Bullet { Vec2 pos; Vec2 vel; };`
- `core/BulletField.hpp/cpp`: menyimpan, menggerakkan, dan membuang bullet.
- `core/BulletPattern.hpp`: kelas abstrak `BulletPattern` dan
  `makeBulletPattern(runSeed, depth)`.
- `core/BulletPatterns.cpp`: implementasi Hujan, Sapuan, Pusaran, Silang.

### Perubahan core

- `Entity::setPos` menjadi `virtual`.
- `Player`: `body()`, `setBody(Vec2)`, `setPos(Pos) override`.
- `StatusEffect`: durasi `float` detik, `tick(float dt)`, `remaining()`.
- `Hiccups`, `Overconfident`, `Scroll`: konstruktor/durasi detik.
- `DungeonGenerator::generate(w, h, rng, floorSeed)`: safe room dari seed.

### Controller

`GameController` menyimpan `runSeed_`, `floorSeed_`, `BulletField bullets_`,
`std::unique_ptr<BulletPattern> pattern_`, `invulnerable_`, `statusClock_`,
`statusDir_`, dan status kontak tembok/peti.

API publik baru:

```cpp
void update(float dt, Vec2 move);
Vec2 playerBody() const;
const std::vector<Bullet>& bullets() const;
bool isInvulnerable() const;
void spawnBullet(Vec2 pos, Vec2 vel);  // dipakai tes dan injeksi terkontrol
```

`movePlayer(Dir)` dihapus. `useItem`, `summary`, `dungeon`, `log`, `fortune`,
`playerPos`, `playerHp`, `playerName`, `depth`, `inventoryNames`,
`statusNames` tetap.

### UI / Platform

- `InputFrame`: tambah `float dt`, `float moveX`, `float moveY`.
- `RaylibInput`: isi `dt` dari `GetFrameTime()` dan `moveX/moveY` dari
  `IsKeyDown` WASD/panah.
- `Viewport`: `viewportOrigin(controller, viewW, viewH)`; `buildViewport`
  tidak lagi memasukkan pemain; legenda memakai `* Peluru`.
- `GameScreen`: memanggil `controller.update(input.dt, {moveX, moveY})`,
  menggambar bullet sebagai pelet dan pemain `@` di posisi pecahan.

## Pola Bullet

Semua pola deterministik, tanpa bidik acak, dan memakai kecepatan konstan.

1. **Hujan**: 6-10 kolom tersebar; tiap kolom menembakkan bullet ke bawah
   dengan jeda tetap dan fase berbeda, membentuk tirai bercelah.
2. **Sapuan**: 5-8 jalur horizontal; emitter bergantian dari kiri/kanan,
   bullet melaju horizontal dengan fase berbeda.
3. **Pusaran**: 1-3 pusat; tiap pusat menembakkan 6-10 lengan radial, sudutnya
   berputar tiap voli.
4. **Silang**: kisi emitter; tiap emitter menembakkan 4 arah diagonal dengan
   fase berbeda.

Batas aman 300 bullet. Pola berhenti menembak saat batas tercapai.

## Seeding

- `runSeed_` disimpan saat `startRun` (dari input atau `random_device`).
- `floorSeed_ = makeFloorSeed(runSeed_, depth)`.
- Peta: `Rng floorRng(floorSeed_)`; `DungeonGenerator` memakai RNG itu.
- Safe room: `seededChance(floorSeed_, kLootRoomSalt, 60)`.
- Indeks ruang loot: `seededRange(floorSeed_, kLootIndexSalt, 1, rooms-2)`.
- Jumlah peti: `seededRange(floorSeed_, kChestCountSalt, 1, 3)`.
- Posisi peti: RNG lokal dari `mixSeed(floorSeed_, kChestPlaceSalt)`.
- Isi peti: `seededChance(floorSeed_, kChestLootSalt + i, 30)`.
- Pola bullet: `makeBulletPattern(runSeed_, depth)`.

## Rendering

- Tile tembok digambar penuh sebagai blok 32x32.
- Bullet digambar setelah tile sebagai pelet 10x10: bingkai tinta gelap 10x10
  dan isi terakota 6x6 di posisi piksel tepat. Di petak tembok, latar blok
  tembok tetap terlihat di sekeliling pelet.
- Pemain digambar `@` di posisi piksel tepat; saat kebal memakai warna kuning.
- Legenda: `@ Kamu`, `* Peluru`, `o Batu`, `C Peti`, `> Tangga`,
  `Zona aman`, `Tembok`.

## Yang Terjadi pada Sistem Lama

- Goblin/Slime/Hantu tidak lagi di-spawn; kelas dan tesnya tetap.
- Pet Rock tetap di-spawn di samping start, tetapi tidak bertindak.
- `Waited`/Pacifist tidak lagi dipicu; kelas Pacifist tetap.
- `SlimeVictim` tidak mungkin terbuka; kelas tetap.
- `WallBump` dipancarkan sekali per kontak dengan tembok (bukan tiap frame).
- Statistik `langkah` dihitung per lintasan batas petak.

## Pengujian

- `test_seed`: determinisme dan rentang helper seed.
- `test_bullets`: gerak, tembus tembok, hilang di safe room/pemain, batas,
  determinisme pola, kepadatan.
- `test_controller`: gerak real-time, collision, peti, tangga, i-frame, mati,
  status detik, seed, determinisme, invarian random play.
- `test_status_items`: durasi detik.
- `test_generator`: safe room dari seed, determinisme.
- `test_viewport`: origin, tanpa pemain di grid, legenda.
- `test_gamescreen`: input dt/held, pemain halus, bullet di atas tembok,
  layout 960x680 dengan `charWidth = 16`.
- `test_smoke`: Vec2.

## Risiko

- Keseimbangan pola perlu tuning; tes hanya menjamin determinisme, kepadatan
  minimum, dan batas aman.
- Gerak bebas + collision radius bisa terasa sempit di koridor 1 petak; radius
  0,32 dipilih agar muat.
- `dt` besar (hitch) bisa membuat tunneling; controller membatasi `dt` maksimum
  0,1 detik.
- Kamera snap per petak bisa terasa kurang halus; di luar cakupan.
