#pragma once

#include "core/Types.hpp"

namespace rogue {

// Satu peluru: posisi dan kecepatan dalam satuan petak per detik.
struct Bullet {
  Vec2 pos;
  Vec2 vel;
};

}  // namespace rogue
