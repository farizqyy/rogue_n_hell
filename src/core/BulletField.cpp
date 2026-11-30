#include "core/BulletField.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/Dungeon.hpp"
#include "core/Tile.hpp"

namespace rogue {

bool BulletField::spawn(Vec2 pos, Vec2 vel) {
  if (bullets_.size() >= kMaxBullets) return false;
  bullets_.push_back(Bullet{pos, vel, pos});
  return true;
}

void BulletField::advance(float dt, const Dungeon& dungeon) {
  const float margin = 2.0f;
  const float maxX = static_cast<float>(dungeon.width()) + margin;
  const float maxY = static_cast<float>(dungeon.height()) + margin;

  std::vector<Bullet> kept;
  kept.reserve(bullets_.size());
  for (const Bullet& bullet : bullets_) {
    const Vec2 from = bullet.pos;
    const Vec2 to = from + bullet.vel * dt;
    const Vec2 delta = to - from;
    const float distance = length(delta);

    // Periksa lintasan, bukan hanya titik akhir, agar frame panjang tidak
    // melompati petak aman atau tepi peta.
    const int samples =
        std::max(1, static_cast<int>(std::ceil(distance / 0.25f)));
    bool dead = false;
    for (int i = 0; i <= samples && !dead; ++i) {
      const float t = static_cast<float>(i) / static_cast<float>(samples);
      const Vec2 p{from.x + delta.x * t, from.y + delta.y * t};
      if (p.x < -margin || p.x > maxX || p.y < -margin || p.y > maxY) {
        dead = true;
        break;
      }
      const Pos cell{static_cast<int>(std::floor(p.x)),
                     static_cast<int>(std::floor(p.y))};
      if (dungeon.inBounds(cell) && dungeon.tile(cell).isSafe()) {
        dead = true;
      }
    }
    if (!dead) kept.push_back(Bullet{to, bullet.vel, from});
  }
  bullets_ = std::move(kept);
}

std::size_t BulletField::removeHits(Vec2 center, float radius) {
  const float reach = kBulletRadius + radius;
  const float reachSq = reach * reach;
  const std::size_t before = bullets_.size();
  bullets_.erase(
      std::remove_if(bullets_.begin(), bullets_.end(),
                     [&](const Bullet& bullet) {
                       // Sapu segmen prev -> pos agar peluru yang melintas
                       // pemain di antara dua frame tetap terkena.
                       const Vec2 delta = bullet.pos - bullet.prev;
                       const float distance = length(delta);
                       const int samples =
                           std::max(1, static_cast<int>(std::ceil(distance / 0.1f)));
                       for (int i = 0; i <= samples; ++i) {
                         const float t =
                             static_cast<float>(i) / static_cast<float>(samples);
                         const float px = bullet.prev.x + delta.x * t - center.x;
                         const float py = bullet.prev.y + delta.y * t - center.y;
                         if (px * px + py * py < reachSq) return true;
                       }
                       return false;
                     }),
      bullets_.end());
  return before - bullets_.size();
}

void BulletField::clear() { bullets_.clear(); }

const std::vector<Bullet>& BulletField::bullets() const { return bullets_; }

std::size_t BulletField::size() const { return bullets_.size(); }

}  // namespace rogue
