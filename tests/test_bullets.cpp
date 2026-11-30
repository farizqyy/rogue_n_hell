// Tes BulletField dan pola bullet: gerak, tembus tembok, safe room, batas.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "check.hpp"
#include "core/BulletField.hpp"
#include "core/BulletPattern.hpp"
#include "core/Dungeon.hpp"
#include "core/Tile.hpp"
#include "core/Types.hpp"

using namespace rogue;

namespace {

Dungeon openMap(int w = 10, int h = 10) {
  Dungeon d(w, h);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) d.tile({x, y}).setType(Floor);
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

// Peluru yang melintas pemain di antara dua frame harus tetap mengenai.
void testBulletSweepsAcrossPlayer() {
  Dungeon d = openMap();
  BulletField f;
  // Awal (5.5, 5.2): jarak 0,3 dari pusat pemain — DI DALAM jangkauan 0,37.
  // Akhir (5.5, 7.2): jarak 1,7 dari pusat — DI LUAR jangkauan, jadi uji
  // titik akhir saja pasti gagal dan hanya sapuan yang menangkapnya.
  CHECK(f.spawn(Vec2{5.5f, 5.2f}, Vec2{0.0f, 20.0f}));
  f.advance(0.1f, d);
  CHECK_EQ(f.removeHits(Vec2{5.5f, 5.5f}, 0.25f), static_cast<std::size_t>(1));
}

void testCap() {
  Dungeon d = openMap();
  BulletField f;
  for (std::size_t i = 0; i < BulletField::kMaxBullets; ++i) {
    CHECK(f.spawn(Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}));
  }
  CHECK(!f.spawn(Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}));
  CHECK_EQ(f.size(), BulletField::kMaxBullets);
  (void)d;
}

void testClear() {
  Dungeon d = openMap();
  BulletField f;
  CHECK(f.spawn(Vec2{1.0f, 1.0f}, Vec2{1.0f, 0.0f}));
  f.clear();
  CHECK(f.bullets().empty());
  CHECK_EQ(f.size(), static_cast<std::size_t>(0));
  (void)d;
}

std::vector<Bullet> runPattern(std::uint32_t seed, int depth, float seconds,
                               const BulletTuning& tuning = BulletTuning{}) {
  Dungeon d = openMap(40, 25);
  BulletField f;
  auto pattern = makeBulletPattern(seed, depth, tuning);
  const int frames = static_cast<int>(seconds * 60.0f);
  for (int i = 0; i < frames; ++i) {
    pattern->update(1.0f / 60.0f, f, d);
    f.advance(1.0f / 60.0f, d);
  }
  return f.bullets();
}

float fastest(const std::vector<Bullet>& bullets) {
  float best = 0.0f;
  for (const Bullet& b : bullets) {
    const float speed = std::sqrt(b.vel.x * b.vel.x + b.vel.y * b.vel.y);
    if (speed > best) best = speed;
  }
  return best;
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
        std::fabs(a[i].pos.y - b[i].pos.y) > 0.01f) {
      different = true;
    }
  }
  CHECK(different);
}

void testNoBulletMovesOnSingleAxis() {
  for (int depth = 1; depth <= 4; ++depth) {
    for (std::uint32_t seed : {1u, 7u, 42u, 99u}) {
      const auto bullets = runPattern(seed, depth, 2.5f);
      CHECK(!bullets.empty());
      for (const Bullet& bullet : bullets) {
        CHECK(std::fabs(bullet.vel.x) > 0.05f);
        CHECK(std::fabs(bullet.vel.y) > 0.05f);
      }
    }
  }
}

void testPatternsAreDense() {
  for (int depth = 1; depth <= 4; ++depth) {
    const auto bullets = runPattern(7u, depth, 2.0f);
    CHECK(bullets.size() >= 20);
    CHECK(bullets.size() <= BulletField::kMaxBullets);
  }
}

void testTuningScalesBulletSpeed() {
  const auto slow = runPattern(7u, 1, 1.0f, BulletTuning{0.5f, 1.0f});
  const auto fast = runPattern(7u, 1, 1.0f, BulletTuning{1.5f, 1.0f});
  CHECK(!slow.empty());
  CHECK(!fast.empty());
  CHECK(fastest(fast) > fastest(slow) * 2.0f);
}

}  // namespace

int main() {
  testBulletMovesWithDt();
  testBulletPassesThroughWalls();
  testBulletDiesInSafeTile();
  testBulletLeavesMap();
  testRemoveHits();
  testBulletSweepsAcrossPlayer();
  testCap();
  testClear();
  testPatternDeterministic();
  testDifferentFloorsDiffer();
  testNoBulletMovesOnSingleAxis();
  testPatternsAreDense();
  testTuningScalesBulletSpeed();
  return check_summary();
}
