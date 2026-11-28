#include "core/Types.hpp"

#include <cmath>
#include <cstdlib>

namespace rogue {

float length(Vec2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }

Vec2 normalized(Vec2 v) {
  const float len = length(v);
  if (len <= 0.0f) return Vec2{};
  return Vec2{v.x / len, v.y / len};
}

Pos step(Pos p, Dir d) {
  switch (d) {
    case Dir::Up:
      return Pos{p.x, p.y - 1};
    case Dir::Down:
      return Pos{p.x, p.y + 1};
    case Dir::Left:
      return Pos{p.x - 1, p.y};
    case Dir::Right:
      return Pos{p.x + 1, p.y};
    case Dir::None:
      break;
  }
  return p;
}

int manhattan(Pos a, Pos b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); }

}  // namespace rogue
