#pragma once

#include "core/Entity.hpp"

namespace rogue {

// Pet Rock: batu peliharaan yang mengikuti pemain sampai menempel.
// Tidak bisa dilukai dan tidak melakukan hal lain.
class PetRock : public Entity {
 public:
  explicit PetRock(Pos pos);

  void takeDamage(int amount) override;

  // Posisi pecahan dalam satuan petak (titik tengah petak = +0.5).
  Vec2 body() const;
  void setBody(Vec2 body);
  void setPos(Pos pos) override;

  char glyph() const override { return 'o'; }
  ColorId color() const override { return ColorId::Brown; }
  bool drawnAtBody() const override { return true; }

 private:
  Vec2 body_;
};

}  // namespace rogue
