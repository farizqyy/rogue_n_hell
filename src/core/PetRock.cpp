#include "core/PetRock.hpp"

#include <cmath>

namespace rogue {

PetRock::PetRock(Pos pos)
    : Entity("Pet Rock", 1, pos),
      body_{static_cast<float>(pos.x) + 0.5f,
            static_cast<float>(pos.y) + 0.5f} {}

Vec2 PetRock::body() const { return body_; }

void PetRock::setBody(Vec2 body) {
  body_ = body;
  Entity::setPos(Pos{static_cast<int>(std::floor(body.x)),
                     static_cast<int>(std::floor(body.y))});
}

void PetRock::setPos(Pos pos) {
  Entity::setPos(pos);
  body_ = Vec2{static_cast<float>(pos.x) + 0.5f,
               static_cast<float>(pos.y) + 0.5f};
}

// Batu tidak merasakan apa-apa.
void PetRock::takeDamage(int) {}

}  // namespace rogue
