#pragma once

#include <cstdint>
#include <memory>

namespace rogue {

class BulletField;
class Dungeon;

// Sumber pola bullet satu lantai. Deterministik dari seed lantai.
class BulletPattern {
 public:
  virtual ~BulletPattern() = default;
  virtual void update(float dt, BulletField& field, const Dungeon& dungeon) = 0;
};

// Skala kesulitan untuk pola: kecepatan peluru dan jeda spawn.
struct BulletTuning {
  float speedScale = 1.0f;
  float intervalScale = 1.0f;
};

// Memilih keluarga pola dari seed run dan kedalaman, lalu membuatnya dengan
// parameter dari seed lantai dan skala kesulitan.
std::unique_ptr<BulletPattern> makeBulletPattern(
    std::uint32_t runSeed, int depth, const BulletTuning& tuning = BulletTuning{});

}  // namespace rogue
