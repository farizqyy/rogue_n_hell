#include "core/Player.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rogue {

Player::Player(std::string name, Pos pos)
    : Entity(std::move(name), kMaxHp, pos),
      body_{static_cast<float>(pos.x) + 0.5f,
            static_cast<float>(pos.y) + 0.5f} {}

void Player::act(Dungeon&, Rng&) {}

Vec2 Player::body() const { return body_; }

void Player::setBody(Vec2 body) {
  body_ = body;
  Entity::setPos(Pos{static_cast<int>(std::floor(body.x)),
                     static_cast<int>(std::floor(body.y))});
}

void Player::setPos(Pos pos) {
  Entity::setPos(pos);
  body_ = Vec2{static_cast<float>(pos.x) + 0.5f,
               static_cast<float>(pos.y) + 0.5f};
}

void Player::heal(int amount) {
  setHp(std::min(kMaxHp, hp() + std::max(0, amount)));
}

std::vector<std::shared_ptr<Item>>& Player::inventory() { return inventory_; }
const std::vector<std::shared_ptr<Item>>& Player::inventory() const {
  return inventory_;
}

int Player::depth() const { return depth_; }
void Player::setDepth(int depth) { depth_ = depth; }

}  // namespace rogue
