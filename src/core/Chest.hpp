#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/Entity.hpp"
#include "core/Item.hpp"

namespace rogue {

// Peti di ruang loot: entity pasif dengan 1 HP yang membawa item. Pemain
// membukanya saat menyentuh peti; isinya diambil GameController.
class Chest : public Entity {
 public:
  static constexpr int kHp = 1;

  Chest(Pos pos, std::vector<std::shared_ptr<Item>> loot);

  const std::vector<std::shared_ptr<Item>>& loot() const;

  // Menyerahkan seluruh isi dan mengosongkan peti.
  std::vector<std::shared_ptr<Item>> takeLoot();

  char glyph() const override { return 'C'; }
  ColorId color() const override { return ColorId::LightGreen; }

 private:
  std::vector<std::shared_ptr<Item>> loot_;
};

}  // namespace rogue
