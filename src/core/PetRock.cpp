#include "core/PetRock.hpp"

#include <cmath>

#include "core/Dungeon.hpp"
#include "core/Movement.hpp"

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

void PetRock::act(Dungeon& dungeon, Rng&) {
  const Entity* player = dungeon.player();
  if (player == nullptr) return;
  if (manhattan(pos(), player->pos()) > 1) {
    moveToward(dungeon, *this, player->pos(), false);
  }
}

// Batu tidak merasakan apa-apa.
void PetRock::takeDamage(int) {}

std::string PetRock::taunt() const { return "Pet Rock: ..."; }

}  // namespace rogue
