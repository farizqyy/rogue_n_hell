#pragma once

#include "core/Types.hpp"

namespace rogue {

// Satu peluru: posisi dan kecepatan dalam satuan petak per detik.
// prev = posisi sebelum frame terakhir; dipakai untuk menyapu lintasan
// tabrakan. Hanya BulletField yang membuat Bullet.
struct Bullet {
  Vec2 pos;
  Vec2 vel;
  Vec2 prev;
};

}  // namespace rogue
