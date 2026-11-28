#pragma once

#include <string>

#include "core/Entity.hpp"

namespace rogue {

// Pet Rock: batu peliharaan yang mengikuti pemain sampai menempel.
// Tidak bisa dilukai dan tidak melakukan hal lain.
class PetRock : public Entity {
 public:
  explicit PetRock(Pos pos);

  void act(Dungeon& dungeon, Rng& rng) override;
  void takeDamage(int amount) override;
  std::string taunt() const override;

  // Posisi pecahan dalam satuan petak (titik tengah petak = +0.5).
  Vec2 body() const;
  void setBody(Vec2 body);
  void setPos(Pos pos) override;

 private:
  Vec2 body_;
};

}  // namespace rogue
