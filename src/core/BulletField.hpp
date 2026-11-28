#pragma once

#include <cstddef>
#include <vector>

#include "core/Bullet.hpp"
#include "core/Types.hpp"

namespace rogue {

class Dungeon;

// Kumpulan peluru yang bergerak bebas di atas peta. Peluru tidak menempati
// petak: ia menembus tembok, hilang saat keluar peta atau memasuki petak aman,
// dan dihapus manual saat mengenai pemain.
class BulletField {
 public:
  static constexpr std::size_t kMaxBullets = 300;
  static constexpr float kBulletRadius = 0.12f;

  // Menambah peluru; false bila sudah mencapai batas aman.
  bool spawn(Vec2 pos, Vec2 vel);

  // Memajukan semua peluru sebesar dt detik, lalu membuang yang keluar peta
  // atau memasuki petak aman.
  void advance(float dt, const Dungeon& dungeon);

  // Membuang peluru yang menyentuh lingkaran (center, radius). Mengembalikan
  // jumlah peluru yang dibuang.
  std::size_t removeHits(Vec2 center, float radius);

  void clear();

  const std::vector<Bullet>& bullets() const;
  std::size_t size() const;

 private:
  std::vector<Bullet> bullets_;
};

}  // namespace rogue
