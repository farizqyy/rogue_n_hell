#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/Entity.hpp"

namespace rogue {

class Item;

// Pemain. Gerakannya diatur GameController secara real-time.
class Player : public Entity {
 public:
  static constexpr int kMaxHp = 1'000'000;

  Player(std::string name, Pos pos);

  // Posisi pecahan dalam satuan petak (titik tengah petak = +0.5).
  Vec2 body() const;
  void setBody(Vec2 body);
  void setPos(Pos pos) override;

  // Menambah hp, dibatasi kMaxHp. Nilai negatif diabaikan.
  void heal(int amount);

  std::vector<std::shared_ptr<Item>>& inventory();
  const std::vector<std::shared_ptr<Item>>& inventory() const;

  int depth() const;
  void setDepth(int depth);

  char glyph() const override { return '@'; }
  ColorId color() const override { return ColorId::Cyan; }
  bool drawnAtBody() const override { return true; }

 private:
  Vec2 body_;
  std::vector<std::shared_ptr<Item>> inventory_;
  int depth_ = 1;
};

}  // namespace rogue
