#pragma once

#include <string>

#include "core/Item.hpp"

namespace rogue {

// Gulungan Oleng: membuat pemain cegukan selama 5 detik.
class Scroll : public Item {
 public:
  static constexpr float kHiccupSeconds = 5.0f;
  static constexpr int kScoreBonus = 25;

  Scroll();

  std::string use(Player& player) override;
  int scoreBonus() const override;
};

}  // namespace rogue
